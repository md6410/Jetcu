#include "jl_rt.h"
#include "jl_rt_regs.h"

/* Mailboxes 0 to 7 belong to the receive FIFO, 8 is broken on some chips, 9 and 10 send */
#define BOX(queue) (9 + (queue))
#define FIFO_READY (1u << 5)
#define FIFO_LOST (1u << 7)
#define TOO_OLD_MS 500u

uint32_t jl_rt_can_timing(uint32_t kbit)
{
	uint32_t n;

	if (kbit < 10u || kbit > 1000u)
		return 0;
	for (n = 20; n >= 8; n--) {          /* time quanta per bit */
		uint32_t pre = 24000u / (kbit * n), seg2, rest, prop, seg1, jump;
		if (pre < 1u || pre > 256u || pre * kbit * n != 24000u)
			continue;
		seg2 = n / 5u < 2u ? 2u : n / 5u;        /* the sample is at 80 to 85 % of the bit */
		rest = n - 1u - seg2;
		seg1 = rest / 2u > 8u ? 8u : rest / 2u;
		prop = rest - seg1;
		jump = seg2 > 4u ? 4u : seg2;
		if (prop > 8u)
			continue;
		return (pre - 1u) << 24 | (jump - 1u) << 22 | (seg1 - 1u) << 19 | (seg2 - 1u) << 16 | (prop - 1u);
	}
	return 0;
}

static bool wait_mcr(volatile jl_rt_can_regs *r, uint32_t mask, uint32_t value)
{
	uint32_t n = 1000000u;
	while ((r->MCR & mask) != value)
		if (--n == 0)
			return false;
	return true;
}

void jl_rt_can_stop(jl_rt_can *c)
{
	uint32_t irq = IRQ_CAN(c->unit);

	*JL_RT_NVIC_ICER(irq) = 1u << (irq % 32u);
	c->kbit = 0;
	*JL_RT_CCGR(0u) |= 15u << (c->unit == 2 ? 18 : 14);
	CAN(c->unit)->MCR |= CAN_MCR_MDIS;
}

bool jl_rt_can_start(jl_rt_can *c, uint32_t kbit, uint8_t priority)
{
	volatile jl_rt_can_regs *r = CAN(c->unit);
	uint32_t timing = jl_rt_can_timing(kbit), irq = IRQ_CAN(c->unit);
	int k;

	if (c->unit < 1 || c->unit > 2 || !timing)
		return false;
	*JL_RT_NVIC_ICER(irq) = 1u << (irq % 32u);
	*JL_RT_CCGR(0u) |= 15u << (c->unit == 2 ? 18 : 14);
	for (k = 0; k < JL_RT_CAN_QUEUES; k++) {
		c->tx_in[k] = c->tx_out[k] = 0;
		c->tx_busy[k] = false;
	}
	c->rx_in = c->rx_out = 0;

	r->MCR &= ~CAN_MCR_MDIS;
	if (!wait_mcr(r, CAN_MCR_LPM_ACK, 0))
		return false;
	r->MCR |= CAN_MCR_SOFT_RST;
	if (!wait_mcr(r, CAN_MCR_SOFT_RST, 0))
		return false;
	r->MCR |= CAN_MCR_FRZ | CAN_MCR_HALT;
	if (!wait_mcr(r, CAN_MCR_FRZ_ACK, CAN_MCR_FRZ_ACK))
		return false;
	r->MCR = CAN_MCR_FRZ | CAN_MCR_HALT | CAN_MCR_RFEN | CAN_MCR_SRX_DIS | CAN_MCR_AEN | 15u;
	r->CTRL1 = timing;                   /* leaves the state "bus off" by itself */
	r->CTRL2 &= ~(15u << 24 | 1u << 18);     /* 8 filters; the FIFO first */
	for (k = 0; k < 16; k++)
		r->MB[k].CS = r->MB[k].ID = r->MB[k].WORD[0] = r->MB[k].WORD[1] = 0;
	r->RXFGMASK = r->RXMGMASK = r->RX14MASK = r->RX15MASK = 0;       /* take everything */
	for (k = 0; k < JL_RT_CAN_QUEUES; k++)
		r->MB[BOX(k)].CS = CAN_CS_INACTIVE;
	r->IFLAG1 = 0xFFFFFFFFu;
	r->IMASK1 = FIFO_READY | FIFO_LOST | 1u << BOX(0) | 1u << BOX(1);
	r->MCR &= ~(CAN_MCR_HALT | CAN_MCR_FRZ);
	c->kbit = kbit;
	*JL_RT_NVIC_IPR(irq) = (uint8_t)(priority << 4);
	*JL_RT_NVIC_ISER(irq) = 1u << (irq % 32u);
	return wait_mcr(r, CAN_MCR_NOT_RDY, 0);
}

static uint32_t word(const uint8_t *d)
{
	return (uint32_t)d[0] << 24 | (uint32_t)d[1] << 16 | (uint32_t)d[2] << 8 | d[3];
}

static void put(uint8_t *d, uint32_t w)
{
	d[0] = (uint8_t)(w >> 24); d[1] = (uint8_t)(w >> 16); d[2] = (uint8_t)(w >> 8); d[3] = (uint8_t)w;
}

/* The next frame of a queue goes into its mailbox. Interrupts are off, or this is the interrupt. */
static void next(jl_rt_can *c, int q)
{
	volatile jl_rt_can_box *b = &CAN(c->unit)->MB[BOX(q)];
	const jl_rt_can_frame *f;
	uint32_t out = c->tx_out[q];

	c->tx_busy[q] = false;
	if (out == c->tx_in[q])
		return;
	f = &c->tx[q][out & (c->tx_size[q] - 1u)];
	b->ID = f->extended ? f->id & 0x1FFFFFFFu : (f->id & 0x7FFu) << 18;
	b->WORD[0] = word(f->data);
	b->WORD[1] = word(f->data + 4);
	b->CS = CAN_CS_SEND | (f->extended ? CAN_CS_SRR | CAN_CS_IDE : 0u) | (uint32_t)f->len << 16;
	c->tx_out[q] = out + 1u;
	c->tx_since[q] = jl_rt_ms();
	c->tx_busy[q] = true;
}

bool jl_rt_can_send(jl_rt_can *c, int queue, const jl_rt_can_frame *f)
{
	uint32_t in, s;

	if (!c->kbit || f->len > 8 || (unsigned)queue >= JL_RT_CAN_QUEUES)
		return false;
	in = c->tx_in[queue];
	if (in - c->tx_out[queue] >= c->tx_size[queue])
		return false;
	c->tx[queue][in & (c->tx_size[queue] - 1u)] = *f;
	s = jl_rt_lock();
	c->tx_in[queue] = in + 1u;
	if (!c->tx_busy[queue])
		next(c, queue);
	jl_rt_unlock(s);
	return true;
}

bool jl_rt_can_receive(jl_rt_can *c, jl_rt_can_frame *f)
{
	uint32_t out = c->rx_out;

	if (out == c->rx_in)
		return false;
	*f = c->rx[out & (c->rx_size - 1u)];
	c->rx_out = out + 1u;
	return true;
}

void jl_rt_can_irq(jl_rt_can *c)
{
	volatile jl_rt_can_regs *r = CAN(c->unit);
	uint32_t flags = r->IFLAG1;
	int k;

	for (k = 0; k < 6 && (flags & FIFO_READY); k++) {
		uint32_t cs = r->MB[0].CS, id = r->MB[0].ID, in = c->rx_in;
		if (!(cs & CAN_CS_RTR)) {
			if (in - c->rx_out < c->rx_size) {
				jl_rt_can_frame *f = &c->rx[in & (c->rx_size - 1u)];
				f->extended = (cs & CAN_CS_IDE) != 0;
				f->id = f->extended ? id & 0x1FFFFFFFu : id >> 18 & 0x7FFu;
				f->len = (uint8_t)(cs >> 16 & 15u);
				if (f->len > 8)
					f->len = 8;
				put(f->data, r->MB[0].WORD[0]);
				put(f->data + 4, r->MB[0].WORD[1]);
				c->rx_in = in + 1u;
				c->received++;
			} else {
				c->lost++;
			}
		}
		r->IFLAG1 = FIFO_READY;          /* the FIFO moves on */
		flags = r->IFLAG1;
	}
	if (flags & FIFO_LOST) {
		r->IFLAG1 = FIFO_LOST;
		c->lost++;
	}
	for (k = 0; k < JL_RT_CAN_QUEUES; k++)
		if (flags & 1u << BOX(k)) {
			r->IFLAG1 = 1u << BOX(k);
			if ((r->MB[BOX(k)].CS & 0x0F000000u) != CAN_CS_ABORT)
				c->sent++;
			next(c, k);
		}
}

void jl_rt_can_step(jl_rt_can *c)
{
	uint32_t s;
	int k;

	if (!c->kbit)
		return;
	for (k = 0; k < JL_RT_CAN_QUEUES; k++) {
		s = jl_rt_lock();
		if (c->tx_busy[k] && jl_rt_ms() - c->tx_since[k] > TOO_OLD_MS) {
			c->lost += 1u + c->tx_in[k] - c->tx_out[k];
			c->tx_out[k] = c->tx_in[k];
			c->tx_since[k] = jl_rt_ms();
			CAN(c->unit)->MB[BOX(k)].CS = CAN_CS_ABORT;      /* the interrupt says when it is empty */
		}
		jl_rt_unlock(s);
	}
}

bool jl_rt_can_bus_off(const jl_rt_can *c)
{
	return c->kbit && (CAN(c->unit)->ESR1 >> 4 & 3u) >= 2u;
}

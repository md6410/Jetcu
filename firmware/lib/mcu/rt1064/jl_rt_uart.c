#include "jl_rt.h"
#include "jl_rt_regs.h"

/* Clock gates of LPUART1..8: register and place */
static const uint8_t gate[8][2] = { { 5, 24 }, { 0, 28 }, { 0, 12 }, { 1, 24 }, { 3, 2 }, { 3, 6 }, { 5, 26 }, { 6, 14 } };

bool jl_rt_uart_divisor(uint32_t baud, uint32_t *osr, uint32_t *sbr)
{
	uint32_t o, best = 0xFFFFFFFFu;

	if (baud < 600u || baud > 5000000u)
		return false;
	for (o = 32; o >= 4; o--) {          /* more samples per bit are better if the error is the same */
		uint32_t s = (80000000u + baud * o / 2u) / (baud * o), have, error;
		if (s < 1u || s > 8191u)
			continue;
		have = 80000000u / (s * o);
		error = have > baud ? have - baud : baud - have;
		if (error < best) {
			best = error;
			*osr = o;
			*sbr = s;
		}
	}
	return best <= baud / 50u;
}

bool jl_rt_uart_start(jl_rt_uart *u, uint32_t baud, uint8_t priority)
{
	volatile jl_rt_uart_regs *r = UART(u->unit);
	uint32_t osr = 0, sbr = 0, irq = IRQ_UART(u->unit);

	if (u->unit < 1 || u->unit > 8 || !jl_rt_uart_divisor(baud, &osr, &sbr))
		return false;
	*JL_RT_NVIC_ICER(irq) = 1u << (irq % 32u);
	*JL_RT_CCGR(gate[u->unit - 1][0]) |= 3u << gate[u->unit - 1][1];
	r->GLOBAL = 2u;                      /* reset */
	r->GLOBAL = 0;
	r->BAUD = (osr - 1u) << 24 | (osr < 8u ? 1u << 17 : 0u) | (u->two_stops ? 1u << 13 : 0u) | sbr;
	r->FIFO = 3u << 14 | 1u << 7 | 1u << 3;      /* empty, both on */
	r->WATER = 0;                        /* interrupt for every byte; late ones are taken together */
	r->STAT = UART_STAT_CLEAR;
	u->tx_in = u->tx_out = u->rx_in = u->rx_out = 0;
	r->CTRL = UART_CTRL_TE | UART_CTRL_RE | UART_CTRL_RIE;
	*JL_RT_NVIC_IPR(irq) = (uint8_t)(priority << 4);
	*JL_RT_NVIC_ISER(irq) = 1u << (irq % 32u);
	return true;
}

bool jl_rt_uart_send(jl_rt_uart *u, const uint8_t *data, uint32_t len)
{
	uint32_t in = u->tx_in, i, s;

	if (!u->tx_size || len > u->tx_size - (in - u->tx_out))
		return false;
	for (i = 0; i < len; i++)
		u->tx[in++ & (u->tx_size - 1u)] = data[i];
	s = jl_rt_lock();
	u->tx_in = in;
	UART(u->unit)->CTRL |= UART_CTRL_TIE;
	jl_rt_unlock(s);
	return true;
}

uint32_t jl_rt_uart_receive(jl_rt_uart *u, uint8_t *data, uint32_t room)
{
	uint32_t n = 0, out = u->rx_out;

	while (n < room && out != u->rx_in)
		data[n++] = u->rx[out++ & (u->rx_size - 1u)];
	u->rx_out = out;
	return n;
}

void jl_rt_uart_irq(jl_rt_uart *u)
{
	volatile jl_rt_uart_regs *r = UART(u->unit);
	uint32_t status = r->STAT, in = u->rx_in, out = u->tx_out, data;
	int n;

	if (status & UART_STAT_ERRORS) {
		r->STAT = (status & ~UART_STAT_CLEAR) | (status & UART_STAT_ERRORS);
		u->errors++;
	}
	for (n = 0; n < 8 && (r->STAT & UART_STAT_RDRF); n++) {
		data = r->DATA;
		if (in - u->rx_out < u->rx_size)
			u->rx[in++ & (u->rx_size - 1u)] = (uint8_t)data;
		else
			u->lost++;
	}
	u->rx_in = in;
	if (r->STAT & UART_STAT_TDRE)        /* all four places of the FIFO are free */
		for (n = 0; n < 4 && out != u->tx_in; n++)
			r->DATA = u->tx[out++ & (u->tx_size - 1u)];
	u->tx_out = out;
	if (out == u->tx_in)
		r->CTRL &= ~UART_CTRL_TIE;
}

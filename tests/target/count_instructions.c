/*
 * Counts how many instructions one control step costs on a Cortex-M7, in QEMU.
 * Under "-icount shift=0" one instruction takes 1 ns, and the 25 MHz SysTick of the
 * simulated board therefore counts blocks of 40. Not clock cycles: a real M7 does up
 * to two instructions per clock, and waits for memory. Run by tests/run_target_tests.sh.
 */
#include "motor/jl_motor.h"
#include "power/jl_buck.h"
#include "power/jl_rectifier.h"
#include <stdint.h>
extern int main(void);
extern uint32_t _estack;
void reset(void)
{
	*(volatile uint32_t *)0xE000ED88 = 0xF << 20;
	__asm volatile("dsb\nisb");
	main();
	for (;;)
		;
}
void hang(void)
{
	for (;;)
		;
}
__attribute__((section(".vec"), used)) const void *const vec[] = {
	&_estack, (void *)reset, (void *)hang, (void *)hang, (void *)hang, (void *)hang, (void *)hang};
static __attribute__((noinline)) int semi(int op, const void *p)
{
	register int r0 __asm("r0") = op;
	register const void *r1 __asm("r1") = p;
	__asm volatile("bkpt 0xab" : "+r"(r0) : "r"(r1) : "memory", "cc");
	return r0;
}
static void puts_(const char *s) { semi(4, s); }
static void num(uint32_t n)
{
	char b[12];
	int k = 11;
	b[k] = 0;
	do {
		b[--k] = (char)('0' + n % 10);
		n /= 10;
	} while (n);
	puts_(b + k);
}
static void quit(void) { semi(0x18, (void *)0x20026); }
void *memset(void *p, int c, unsigned n)
{
	char *q = p;
	while (n--)
		*q++ = (char)c;
	return p;
}
void *memcpy(void *p, const void *s, unsigned n)
{
	char *q = p;
	const char *r = s;
	while (n--)
		*q++ = *r++;
	return p;
}
#define V(i) in.i[i]
static jl_motor m;
static uint32_t now(void) { return *(volatile uint32_t *)0xE000E018; }
int main(void)
{
	*(volatile uint32_t *)0xE000E014 = 0xFFFFFF;
	*(volatile uint32_t *)0xE000E018 = 0;
	*(volatile uint32_t *)0xE000E010 = 5;
	for (int run = 0; run < 4; run++) {              /* three shunts, then one */
		int mode = run & 1;
		jl_motor_config c;
		memset(&c, 0, sizeof c);
		c.mode = (float)mode;
		c.pole_pairs = 4;
		c.r = 0.035f;
		c.ld = c.lq = 22e-6f;
		c.flux = 0.00085f;
		c.j = 6e-6f;
		c.i_max = 25;
		c.i_brake = 5;
		c.i_trip = 32;
		c.v_min = 9;
		c.v_max = 40;
		c.duty_max = 0.94f;
		c.rpm_max = mode ? 18000 : 30000;
		c.align_s = 0.001f;
		c.i_start = 10;
		c.open_accel = 8000;
		c.open_rpm = 2500;
		c.open_max_s = 0.5f;
		c.retries = 2;
		c.accel = c.decel = 60000;
		c.speed_bw = 15;
		c.observer_gain = 1;
		c.advance_deg = 5;
		c.start_duty = 0.1f;
		jl_motor_board b = {25e-6f, 25e-6f, 0.3e-6f, 1.5e-6f, 41.0f, true, false, run > 1, 2.2e-6f, 0.4e-6f, 1.5e-6f};
		jl_motor_init(&m, &c, &b);
		puts_(m.config_error ? "config bad\n" : "");
		jl_motor_speed(&m, 8000);
		jl_motor_sample in;
		memset(&in, 0, sizeof in);
		in.vbus = 28;
		jl_motor_output o;
		uint32_t worst = 0, sum = 0, n = 0;
		float th = 0;
		for (int k = 0; k < 20000; k++) {
			if (k > 6000 && m.state != JL_MOTOR_RUN) {
				m.state = JL_MOTOR_RUN;
				m.fault = 0;
				m.ctrl = JL_CTRL_SPEED;
			}
			float s_, c_;
			th += 0.05f;
			if (th > 3.14159f)
				th -= 6.283185f;
			jl_sincos(th, &s_, &c_);
			in.i[0] = 5 * c_;
			in.i[1] = 5 * (-0.5f * c_ + 0.866f * s_);
			in.i[2] = -in.i[0] - in.i[1];
			in.dc[0] = 5;
			in.dc[1] = -4;
			in.v[0] = 14 + 8 * c_;
			in.v[1] = 14 + 8 * (-0.5f * c_ + 0.866f * s_);
			in.v[2] = 14 + 8 * (-0.5f * c_ - 0.866f * s_);
			uint32_t t0 = now();
			jl_motor_step(&m, &in, &o);
			uint32_t d = (t0 - now()) & 0xFFFFFF;
			if (k > 6010) {
				sum += d;
				n++;
				if (d > worst)
					worst = d;
			}
		}
		puts_(run > 1 ? "one shunt " : "");
		puts_(mode ? "sixstep " : "foc ");
		puts_("average ");
		num(sum * 40 / n);
		puts_(" worst ");
		num(worst * 40);
		puts_(" instructions, state ");
		num((uint32_t)m.state);
		puts_("\n");
	}
	{
		static jl_buck k;
		jl_buck_config c = {28, 40, 50, 40, 105, 30.5f, 14, 0.0001f};
		jl_buck_board b = {2, 25e-6f, 12.5e-6f, 12.5e-6f, 0.2e-6f, 0.25e-6f, 22e-6f, 2.1e-3f, 29, 2e-6f, 1e-3f, 0.8e-3f};
		jl_buck_sample in;
		jl_buck_output o;
		uint32_t worst = 0, sum = 0;
		jl_buck_init(&k, &c, &b);
		jl_buck_command(&k, JL_BUCK_DOWN);
		memset(&in, 0, sizeof in);
		in.v_in = 75;
		for (int n = 0; n < 5000; n++) {
			in.v_out = 27.9f + 0.001f * (float)(n % 100);
			in.i[0] = in.i[1] = n < 1000 ? 0.0f : 15.0f + 0.01f * (float)(n % 37);
			uint32_t t0 = now();
			jl_buck_step(&k, &in, &o);
			uint32_t d = (t0 - now()) & 0xFFFFFF;
			if (n >= 1000) {
				sum += d;
				worst = d > worst ? d : worst;
			}
		}
		puts_("converter average ");
		num(sum * 40 / 4000);
		puts_(" worst ");
		num(worst * 40);
		puts_(" instructions, state ");
		num((uint32_t)k.state);
		puts_("\n");
	}
	{
		static jl_rectifier r;
		jl_rectifier_config c = {50e-6f, 50e-6f, 1e-6f, 1e-6f, 6, 4, 2.5f};
		jl_rectifier_output o;
		uint32_t worst = 0, sum = 0, count = 0;
		float th = 0, i[3];
		jl_rectifier_init(&r, &c);
		jl_rectifier_enable(&r, true);
		for (int n = 0; n < 9000; n++) {
			th = jl_wrap(th + JL_TWO_PI * 2030.0f * 50e-6f);
			for (int k = 0; k < 3; k++) {        /* flat for 120 degrees, falling at both ends */
				float s_, c_;
				jl_sincos(th - (float)k * 2.0943951f + 3.14159f, &s_, &c_);
				i[k] = jl_clamp(7.5f + 40.0f * (c_ - 0.5f), 0, 15);
			}
			uint32_t t0 = now();
			jl_rectifier_step(&r, i, th, 2030.0f, &o);
			uint32_t d = (t0 - now()) & 0xFFFFFF;
			if (n >= 3000) {
				sum += d;
				count += o.active;
				worst = d > worst ? d : worst;
			}
		}
		puts_("rectifier average ");
		num(sum * 40 / 6000);
		puts_(" worst ");
		num(worst * 40);
		puts_(count == 6000 ? " instructions, works all the time\n" : " instructions, BUT IT DOES NOT WORK\n");
	}
	quit();
	return 0;
}

/* The rules of the ESP32 program for the test in the browser, see socket.mjs. */
#include <string.h>
#include "bridge.h"
#define EXPORT(name) __attribute__((export_name(#name)))
__attribute__((import_module("env"), import_name("to_ecu"))) void to_ecu(const uint8_t *d, uint32_t n);

static bridge b;
static jl_link from;
static uint8_t in[4096];
static void send(void *c, const uint8_t *d, uint32_t n) { (void)c; to_ecu(d, n); }
__attribute__((no_builtin)) void *memset(void *to, int v, size_t n) { char *t = to; while (n--) *t++ = (char)v; return to; }
__attribute__((no_builtin)) void *memcpy(void *to, const void *f, size_t n) { char *t = to; const char *s = f; while (n--) *t++ = *s++; return to; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strncmp(const char *x, const char *y, size_t n) { for (; n && *x == *y && *x; n--) { x++; y++; } return n ? *x - *y : 0; }
int strcmp(const char *x, const char *y) { return strncmp(x, y, (size_t)-1); }

EXPORT(input) uint8_t *input(void) { return in; }
EXPORT(init) void init(int locked) { bridge_init(&b, locked, send, 0); }
EXPORT(open) void open_(int k) { bridge_open(&b, k); }
EXPORT(shut) void shut(int k) { bridge_close(&b, k); }
EXPORT(take) int take(int k) { return bridge_take(&b, k); }
EXPORT(data) void data(int k, uint32_t n) { bridge_data(&b, k, in, n); }
EXPORT(from_ecu) void from_ecu(uint32_t n) { for (uint32_t i = 0; i < n; i++) if (jl_link_byte(&from, in[i])) bridge_from_ecu(&b, &from); }
EXPORT(holder) int holder(void) { return b.holder; }
EXPORT(locked) int locked(void) { return b.locked; }
EXPORT(can_kbit) uint32_t can_kbit(void) { return b.can_kbit; }

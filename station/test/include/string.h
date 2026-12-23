/* For building without a C library, see bridge.c. */
#include <stddef.h>
void *memset(void *to, int v, size_t n);
void *memcpy(void *to, const void *from, size_t n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);

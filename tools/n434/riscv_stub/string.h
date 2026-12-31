/* only for make check-target: in Dinghy, libc.c provides these functions */
#include <stddef.h>
void *memset(void *, int, size_t); void *memcpy(void *, const void *, size_t); int memcmp(const void *, const void *, size_t);
void *memmove(void *, const void *, size_t); size_t strlen(const char *);

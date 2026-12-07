#include "prelude.h"
#include "klib.h"

void *memcpy(void *dst, void const *src, size_t n)
{
	u8 *d = dst;
	u8 const *s = src;

	while (n--)
		*d++ = *s++;

	return dst;
}

void *memset(void *dst, int c, size_t n)
{
	u8 *d = dst;

	while (n--)
		*d++ = (u8)c;

	return dst;
}

int memcmp(void const *a, void const *b, size_t n)
{
	u8 const *pa = a;
	u8 const *pb = b;

	while (n--) {
		if (*pa != *pb)
			return *pa - *pb;

		pa++;
		pb++;
	}

	return 0;
}

char *strcpy(char *dst, char const *src)
{
	char *d = dst;

	while (*src != '\0')
		*d++ = *src++;

	*d = '\0';

	return dst;
}

int strcmp(char const *a, char const *b)
{
	while (*a != '\0' && *a == *b) {
		a++;
		b++;
	}

	return (u8)*a - (u8)*b;
}

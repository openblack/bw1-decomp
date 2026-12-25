#include <stddef.h>

size_t strlen_tail(const char* string)
{
	const char* end = string;
	char        c = *end++;
	while (c)
	{
		c = *end++;
	}
	return end - string - 1;
}

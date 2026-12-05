#include <stddef.h>

__attribute__((noinline))
size_t my_strlen(const char *s)
{
    const char *p = s;

    while (*p)
        p++;

    return (size_t)(p - s);
}

int main(void)
{
    iss_putint((int)my_strlen("Hello"));
    return 0;
}
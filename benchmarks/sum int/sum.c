#include <stddef.h>
__attribute__((noinline))
unsigned long long sum64(const unsigned long long numbers[], unsigned count)
{
    unsigned long long sum = 0;

    for (unsigned i = 0; i < count; i++)
        sum += numbers[i];

    return sum;
}

int main(void)
{
    static const unsigned long long numbers[16] = {
        1, 2, 3, 4, 5, 6, 7, 8,
        9, 10, 11, 12, 13, 14, 15, 0xFFFFFFFFULL
    };

    unsigned long long sum = sum64(numbers, 16);

    iss_puthex((unsigned)(sum >> 32));  // high
    iss_putchar(' ');
    iss_puthex((unsigned)sum);         // low

    return 0;
}
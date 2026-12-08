#define ISS_CALL __attribute__((naked, noinline, unused)) static
ISS_CALL void iss_putchar(int byte)                     { __asm volatile("svc #0x10\n bx lr"); }
ISS_CALL void iss_puts(const char *text)                 { __asm volatile("svc #0x11\n bx lr"); }
ISS_CALL void iss_putint(int value)                     { __asm volatile("svc #0x12\n bx lr"); }
ISS_CALL void iss_puthex(unsigned value)                { __asm volatile("svc #0x13\n bx lr"); }
ISS_CALL int iss_getchar(void)                          { __asm volatile("svc #0x14\n bx lr"); }
ISS_CALL int iss_getint(void)                           { __asm volatile("svc #0x15\n bx lr"); }
ISS_CALL int iss_read(int fd, void *buf, unsigned n)     { __asm volatile("svc #0x22\n bx lr"); }
ISS_CALL int iss_write(int fd, const void *buf, unsigned n) { __asm volatile("svc #0x23\n bx lr"); }
__attribute__((naked, noreturn)) static void iss_exit(int status) {
    __asm volatile("svc #0x00\n1: b 1b");
}
#undef ISS_CALL
extern unsigned char __bss_start__[], __bss_end__[];
int main(void);
__attribute__((noreturn)) void _start(void) {
    /* The dump loader places .data at its RAM address; clear .bss here. */
    for (unsigned char *p = __bss_start__; p < __bss_end__; ++p) *p = 0;
    iss_exit(main());
}
__attribute__((section(".vectors"), used))
static void *const vectors[2] = { (void *)0x20040000, (void *)_start };
/* ===== end of runtime block: write your program below ===== */

//to assign a unique number to every calculator command
enum 
{ OP_ADD = 1, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_POW, OP_GCD, OP_ISQRT, OP_FACT,  OP_AND, OP_OR,
    OP_XOR, OP_SHL, OP_SHR, OP_POPCNT 
 };


//total number of calcuations the program will run
#define NUM_COMMANDS 30

//which operation to perform, operations are tested twice 
int cmd_op[NUM_COMMANDS] = {
    OP_ADD, OP_ADD, OP_SUB, OP_SUB, OP_MUL,
    OP_MUL, OP_DIV, OP_DIV, OP_MOD, OP_MOD,
    OP_POW, OP_POW, OP_GCD, OP_GCD, OP_ISQRT,
    OP_ISQRT, OP_FACT, OP_FACT, OP_AND, OP_AND,
    OP_OR, OP_OR, OP_XOR, OP_XOR, OP_SHL,
    OP_SHL, OP_SHR, OP_SHR, OP_POPCNT, OP_POPCNT
};
//first input
int cmd_a[NUM_COMMANDS] = {
    25, -15, 100, 12, 14,
    -7, 144, 100, 149, 25,
    3, 2, 84, 105, 169,
    250, 5, 7, 0xF3, 0xFF,
    0xA0, 0x12, 0xFF, 0xAA, 5,
    3, 80, 256, 0x12345678, 0x0000FFFF
};
// second input
int cmd_b[NUM_COMMANDS] = {
    17, 40, 37, 30, 6,
    9, 12, 0, 12, 5,
    5, 10, 36, 45, 0,
    0, 0, 0, 0x3A, 0x0F,
    0x0F, 0x34, 0x55, 0xAA, 4,
    5, 4, 3, 0, 0
};
//the known correct answer
int cmd_expected[NUM_COMMANDS] = {
    42, 25, 63, -18, 84,
    -63, 12, -1, 5, 0,
    243, 1024, 12, 15, 13,
    15, 120, 5040, 0x32, 0x0F,
    0xAF, 0x36, 0xAA, 0, 80,
    96, 5, 32, 13, 16
};

int history_result[NUM_COMMANDS]; // store the acutl answer our calculator computed
int history_passed[NUM_COMMANDS]; // store 1 if actual == expected or 0 if failed

int calc_add(int a, int b)
{
    return a+b;
}

int calc_sub(int a, int b)
{
    return a-b;
}

int calc_mul(int a, int b)
{
    return a*b;
}

// bare metal C does not support / or %, so this is repeated subtraction division
int calc_div(int a, int b)
{
    if(b ==0)
    {
        return -1;
    }
    //make numbers positive 
    int sign = 1;
    if(a < 0) 
    {
        a =-a;
        sign = -sign;
    }

    if(b < 0)
    {
        b =-b;
        sign =-sign;
    }

    int count =0;
    while(a >= b)
    {
        a = a -b;
        count ++;
    }
    // remeber the sign
    if(sign < 0)
    {
        return -count;
    }

    return count;
}
//repeated subtraction remainder
int calc_mod(int a, int b)
{
    if(b ==0)
    {
        return -1;
    }

    int neg = 0;
    if(a < 0) 
    {
        a = -a;
        neg = 1;
    }
    if(b < 0)
    {
        b = -b;

    }

    while (a >= b)
    {
        a = a -b;
    }
    if(neg == 1)
    {
        return -a;
    }
    return a;
}

int calc_pow(int base, int exp)
{
    if(exp < 0)
    {
        return 0;
    }
    int result = 1;
    for(int i =0; i <exp; i++)
    {
        result = result * base;
    }
    return result;
}

int calc_gcd(int a, int b)
{
    if(a<0)
    {
        a =-a;
    }
    if(b < 0)
    {
        b =-b;
    }
    if(a==0)
    {
        return b;
    }
    if(b==0)
    {
        return a;
    }

    while(a != b)
    {
        if(a > b)
        {
            a = a-b;
        }
        else
            { 
                b= b-a;
            }
    }
    return a;
}

int calc_isqrt(int n)
{
    if( n < 0)
    {
        return -1;
    }
    int i = 0;
    while ((i+1) * (i + 1) <= n)
    {
        i++;
    }
    return i;
}

int calc_factorial (int n)
{
    if (n < 0)
    {
        return -1;
    }
    int result = 1;
    for(int i =2; i <=n; i++)
    {
        result = result *i;
    }
        return result;
}
int calc_popcount(unsigned int x)
{
    int count = 0;
    while (x != 0u)
    {
        x = x& (x-1u);
        count++;
    }
    return count;
}

int calc_bitwise (int op, int a, int b)
{
    unsigned int ua = (unsigned int)a;
    unsigned int ub = (unsigned int)b;

    if(op == OP_AND) 
    {
        return (int) ( ua & ub);
    }

    if(op == OP_OR)
    {
        return (int) (ua | ub);
    }

    if(op == OP_XOR)
    {
        return (int) (ua ^ ub);
    }

    if(op == OP_SHL)
    {
        return (int) (ua << (ub & 31));
    }
    if(op == OP_SHR)
    {
        return (int) (ua >> (ub & 31));
    }
    if(op == OP_POPCNT)
    {
        return calc_popcount(ua);
    }
    return 0;
}

const char *get_op_name(int op)
{
    if(op == OP_ADD)    return "ADD";
    if (op == OP_SUB)    return "SUB";
    if (op == OP_MUL)    return "MUL";
    if (op == OP_DIV)    return "DIV";
    if (op == OP_MOD)    return "MOD";
    if (op == OP_POW)    return "POW";
    if (op == OP_GCD)    return "GCD";
    if (op == OP_ISQRT)  return "SQRT";
    if (op == OP_FACT)   return "FACT";
    if (op == OP_AND)    return "AND";
    if (op == OP_OR)     return "OR";
    if (op == OP_XOR)    return "XOR";
    if (op == OP_SHL)    return "SHL";
    if (op == OP_SHR)    return "SHR";
    if (op == OP_POPCNT) return "POP";
    return "UNK";
}

void print_binary16(unsigned int val)
{
    iss_puts("0b");
    for(int i =15; i >=0; i--)
    {
        unsigned int bit = (val >> i) & 1u;
        if(bit == 1u)
        {
            iss_putchar('1');
        }
        else 
        {
            iss_putchar('0');
        }
        if(i > 0 && ( i & 3) == 0)
        {
            iss_putchar('_');
        }
    }
}

int run_command (int op, int a, int b) 
{
    if(op == OP_ADD)
    {
        return calc_add(a, b);
    }

    if(op == OP_SUB)
    {
        return calc_sub(a,b);
    }
    if(op == OP_MUL)
    {
        return calc_mul(a, b);
    }
    if(op == OP_DIV)
    {
        return calc_div(a, b);
    }

    if(op == OP_MOD)
    {
        return calc_mod(a, b);
    }
    if(op == OP_POW)
    {
        return calc_pow(a,b);
    }

    if(op == OP_GCD)
    {
        return calc_gcd(a, b);
    }

    if( op == OP_ISQRT)
    {
        return calc_isqrt(a);
    }

    if(op == OP_FACT)
    {
        return calc_factorial(a);
    }

    return calc_bitwise (op, a, b);
}

void print_result_lines(int index, int op, int a, int b, int result, int ok)
{
    iss_putchar('[]');
    if(index + 1 < 10)
    {
        iss_putchar('0');
    }
    iss_putint(index + 1);
    iss_puts("] ");
    iss_puts(get_op_name(op));
    iss_puts("(");
    iss_putint(a);
    iss_puts(", ");
    iss_putint(b);
    iss_puts(") = ");
    iss_putint(result);

    if(ok == 1)
    {
        iss_puts(" [OK]\n");
    }
    else
    {
        iss_puts(" [FAIL]\n");
    }

}

int main(void)
{
    int passed   = 0;
    int failed   = 0;
    int checksum = 0;
    int min_val  = 0;
    int max_val  = 0;


    iss_puts("=== Bare-Metal Integer & Bitwise Caculator ==\n");


    for(int i =0; i < NUM_COMMANDS; i++)
    {
        int res = run_command(cmd_op[i],cmd_a[i], cmd_b[i]);
        int ok = 0;
        if(res == cmd_expected[i])
        {
            ok = 1;
        }
        history_result[i] = res;
        history_passed[i] = ok;

        if(i==0 || res < min_val)
        {
            min_val = res;
        }

        if(i == 0 || res > max_val)
        {
            max_val = res;
        }

        checksum = checksum ^ (res + ( i* 17));

        if(ok == 1)
        {
            passed++;
        }
        else
        {
            failed++;
        }

        print_result_lines(i, cmd_op[i], cmd_a[i], cmd_b[i], res, ok );
    }


    iss_puts("--- Summary ---\n");
    iss_puts("Passed: ");
    iss_putint(passed);
    iss_puts(" / ");
    iss_putint(NUM_COMMANDS);
    iss_putchar('\n');

    iss_puts("Min result: ");
    iss_putint(min_val);
    iss_puts(" | Max result: ");
    iss_putint(max_val);
    iss_putchar('\n');

    iss_puts("Checksum (hex): ");
    iss_puthex((unsigned int)checksum);
    iss_puts(" | Low16: ");
    print_binary16((unsigned int)checksum);
    iss_putchar('\n');

    if (failed == 0 && passed == NUM_COMMANDS) {
        iss_puts("ALL TESTS PASSED\n");
        return 0;
    }

    iss_puts("TEST FAILURES DETECTED\n");
    return 1;

    
}
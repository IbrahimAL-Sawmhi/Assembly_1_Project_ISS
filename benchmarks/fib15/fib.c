/* ===== CSCE 2303 bare-metal runtime: leave this block unchanged =====
 * No headers, standard library, libgcc, heap, or operating system.
 * ARM AAPCS passes arguments/results in r0-r3, matching the course SVC ABI.
 * Naked wrappers contain only basic assembly; the SVC preserves other registers.
 */
/* ===== CSCE 2303 bare-metal runtime: leave this block unchanged =====
 * No headers, standard library, libgcc, heap, or operating system.
 * ARM AAPCS passes arguments/results in r0-r3, matching the course SVC ABI.
 * Naked wrappers contain only basic assembly; the SVC preserves other registers.
 */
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
#define ISS_SVC __attribute__((naked, noinline, unused)) static
ISS_SVC unsigned long long iss_instret(void)        { __asm volatile("svc #0x30\n bx lr"); }
ISS_SVC unsigned long long iss_cycles(void)         { __asm volatile("svc #0x31\n bx lr"); }
ISS_SVC unsigned iss_rand(void)                     { __asm volatile("svc #0x32\n bx lr"); }
ISS_SVC void iss_dump_regs(void)                    { __asm volatile("svc #0x40\n bx lr"); }
ISS_SVC void iss_dump_mem(const void *p, unsigned n) { __asm volatile("svc #0x41\n bx lr"); }
ISS_SVC void iss_trace_on(void)                     { __asm volatile("svc #0x42\n bx lr"); }
ISS_SVC void iss_trace_off(void)                    { __asm volatile("svc #0x43\n bx lr"); }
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
__attribute__((noinline))
int fib(int n)
{
    if (n == 0)
        return 0;
    if (n == 1)
        return 1;
    return fib(n - 1) + fib(n - 2);
}

int main(void)
{
    volatile int n = 15;

    /* 1. Measure empty overhead (caller + counter-read SVCs) */
    unsigned long long i0 = iss_instret();
    unsigned long long i1 = iss_instret();
    unsigned long long inst_overhead = i1 - i0;

    unsigned long long c0 = iss_cycles();
    unsigned long long c1 = iss_cycles();
    unsigned long long cyc_overhead = c1 - c0;

    /* 2. Measure fib(15) */
    __asm volatile("" ::: "memory");
    unsigned long long i_start = iss_instret();
    unsigned long long c_start = iss_cycles();
    volatile int result = fib(n);
    unsigned long long c_end = iss_cycles();
    unsigned long long i_end = iss_instret();
    __asm volatile("" ::: "memory");

    unsigned long long raw_insts  = i_end - i_start;
    unsigned long long raw_cycles = c_end - c_start;

    unsigned long long true_insts  = raw_insts  - inst_overhead;
    unsigned long long true_cycles = raw_cycles - cyc_overhead;

    iss_puts("Result: ");     iss_putint(result);             iss_putchar('\n');
    iss_puts("Inst overhead: "); iss_putint((int)inst_overhead); iss_putchar('\n');
    iss_puts("Cyc overhead:  "); iss_putint((int)cyc_overhead);  iss_putchar('\n');
    iss_puts("True insts:    "); iss_putint((int)true_insts);    iss_putchar('\n');
    iss_puts("True cycles:   "); iss_putint((int)true_cycles);   iss_putchar('\n');

    return 0;
}
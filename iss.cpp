/* iss.cpp -- CSCE 2303 Cortex-M0 simulator skeleton (C++ port).
   Build: g++ -std=c++17 -O2 -Wall -o iss iss.cpp      Run: ./iss prog.dump */
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <array>

namespace {

constexpr uint32_t ROM_BASE  = 0x00000000u;
constexpr uint32_t ROM_SIZE  = 1u << 20;              /* 1 MB   */
constexpr uint32_t RAM_BASE  = 0x20000000u;
constexpr uint32_t RAM_SIZE  = 256u << 10;            /* 256 KB */
constexpr uint64_t MAX_INSTR = 100000000ull;

std::array<uint8_t, ROM_SIZE> rom{};
std::array<uint8_t, RAM_SIZE> ram{};
uint32_t r[16];                    /* r[13] = sp, r[14] = lr, r[15] = pc */
int      N, Z, C, V;               /* the APSR flags */
uint64_t instret;

[[noreturn]] void fault(const char *kind)
{
    std::fprintf(stderr, "FAULT %s at pc=0x%08x\n", kind, r[15]);
    std::exit(255);
}

/* Pointer to the byte at addr, or nullptr if addr is unmapped. */
uint8_t *mem_ptr(uint32_t addr)
{
    if (addr - ROM_BASE < ROM_SIZE) return &rom[addr - ROM_BASE];
    if (addr - RAM_BASE < RAM_SIZE) return &ram[addr - RAM_BASE];
    return nullptr;
}

uint32_t read_mem(uint32_t addr, int size)       /* size = 1, 2 or 4 */
{
    if (addr % size) fault("UNALIGNED");
    const uint8_t *p = mem_ptr(addr);
    if (!p) fault("BUS");
    uint32_t v = 0;
    for (int i = size - 1; i >= 0; i--)                  /* little-endian */
        v = (v << 8) | p[i];
    return v;
}

void write_mem(uint32_t addr, uint32_t v, int size)
{
    if (addr % size) fault("UNALIGNED");
    if (addr - RAM_BASE >= RAM_SIZE) fault("BUS");       /* only RAM is writable */
    for (int i = 0; i < size; i++)
        ram[addr - RAM_BASE + i] = static_cast<uint8_t>(v >> (8 * i));
}

/* Load a `readelf -x` dump. A data line looks like
     "  0x00000100 094811df 0a2000f0 03f812df 002000df .H... ......"
   The 35 characters after the address hold up to 16 bytes; the rest is ASCII. */
void load_dump(const char *path)
{
    std::FILE *f = std::fopen(path, "r");
    if (!f) { std::perror(path); std::exit(253); }
    char line[256];
    while (std::fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ') s++;
        if (std::strncmp(s, "0x", 2) != 0) continue;     /* headers, blank lines */
        uint32_t addr = static_cast<uint32_t>(std::strtoul(s, &s, 16));
        s++;                                             /* the space after the address */
        for (int i = 0; i + 1 < 35 && s[i] && s[i] != '\n'; ) {
            if (s[i] == ' ') { i++; continue; }
            unsigned byte;
            if (std::sscanf(s + i, "%2x", &byte) != 1) break;
            uint8_t *p = mem_ptr(addr++);
            if (!p) { std::fprintf(stderr, "load error\n"); std::exit(253); }
            *p = static_cast<uint8_t>(byte);
            i += 2;
        }
    }
    std::fclose(f);
}

void reset()
{
    r[13] = read_mem(0, 4);                  /* initial sp   */
    uint32_t pc = read_mem(4, 4);            /* reset vector */
    r[15] = pc;                              /* diagnostic uses the reset vector */
    if (!(pc & 1)) fault("INVSTATE");
    r[15] = pc & ~1u;
    r[14] = 0xFFFFFFFFu;
}

void set_nz(uint32_t x) { N = static_cast<int>(x >> 31); Z = (x == 0); }

void svc(int n)
{
    switch (n) {
    case 0x00: std::exit(r[0] & 0xFF);                               /* EXIT    */
    case 0x10: std::putchar(r[0] & 0xFF); break;                     /* PUTCHAR */
    case 0x11: for (uint32_t a = r[0]; read_mem(a, 1); a++)          /* PUTS    */
                   std::putchar(static_cast<int>(read_mem(a, 1)));
               break;
    case 0x12: std::printf("%d", static_cast<int32_t>(r[0])); break; /* PUTINT  */
    /* TODO: the other services in section 5 of the handout */
    default:   fault("UNDEFINED");
    }
}

/* Execute one instruction. r[15] holds the address of the current
   instruction; an instruction that reads pc must see r[15] + 4. */
void step()
{
    uint32_t pc = r[15];
    uint32_t hw = read_mem(pc, 2);
    uint32_t next = pc + 2;

    if ((hw >> 11) >= 0x1D) {                     /* 11101, 11110, 11111: 32-bit */
        uint32_t hw2 = read_mem(pc + 2, 2);
        (void)hw2;
        next = pc + 4;
        fault("UNDEFINED");                       /* TODO: BL, from hw and hw2 */
    }
    else if ((hw & 0xF800) == 0x2000) {           /* MOVS Rd, #imm8 */
        int rd = (hw >> 8) & 7;
        r[rd] = hw & 0xFF;
        set_nz(r[rd]);
    }
    else if ((hw & 0xF800) == 0xE000) {           /* B label (unconditional) */
        int32_t off = hw & 0x7FF;
        if (off & 0x400) off -= 0x800;            /* sign-extend 11 bits */
        next = pc + 4 + off * 2;
    }
    else if ((hw & 0xFF00) == 0xDF00) {           /* SVC #imm8 */
        svc(hw & 0xFF);
    }
    /* TODO: the other instructions in section 4 of the handout */
    else {
        fault("UNDEFINED");
    }

    r[15] = next;
    instret++;
    /* TODO: write a trace line here when --trace is given (section 6) */
}

} // namespace

bool dis_asm = 0;
char* trace_file = NULL;
uint64_t max_instr = MAX_INSTR;
uint32_t seed = 2463534242;
char* cpu = "m0";
char* program = NULL;



int main(int argc, char **argv)
{
    /* TODO: parse the options in section 6 */
    //if (argc != 2) { std::fprintf(stderr, "usage: %s PROGRAM\n", argv[0]); return 2; }

    for (size_t i = 1; i <= argc - 1; i++)
    {
        if (!strcmp(argv[i], "--disasm")) {
            dis_asm = 1;                            // set disasm flag
        }

        else if (!strcmp(argv[i], "--trace")) {
            trace_file = argv[++i];
        }
            
        else if (!strcmp(argv[i], "--max-instr")) {
            max_instr = strtoull(argv[++i], NULL, 0);            
        }
        
        else if (!strcmp(argv[i], "--seed")) {
            seed = strtoull(argv[++i], NULL, 0);   
        }
        
        else if (!strcmp(argv[i], "--cpu")) {

            cpu = argv[++i];
        }

        else if (strncmp(argv[i], "--", 2) == 0)        // checks for invalid arguments
        {
            std::fprintf(stderr, "unknown argument at i=%s\n", argv[i]);
            return 2;
        }

        else {
            program = argv[argc - 1];
        }


        
    }

    if (!program) {
        std::fprintf(stderr, "usage: %s PROGRAM\n", argv[0]); 
        return 2;
    }
    load_dump(program);
    reset();
    for (;;) {
        if (instret >= max_instr) {
            std::fprintf(stderr, "LIMIT at pc=0x%08x\n", r[15]);
            std::exit(254);
        }
        step();
    }
}

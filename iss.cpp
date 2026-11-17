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

// Parsing options (Member C):

bool dis_asm = 0;
const char* trace_file = NULL;
std::FILE* trace_fp = nullptr;
uint64_t max_instr = MAX_INSTR;
uint32_t seed = 2463534242;
const char* cpu = "m0";
const char* program = NULL;


struct MemWrite {           // to trace memory writes effecitvely
    uint32_t addr;  
    uint32_t val;
    int size;
};

MemWrite mem_writes[16];   
int num_mem_writes = 0;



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

    // tracing memory writes:

    if (trace_fp && num_mem_writes < 16) {
        if (size == 1)      v = v & 0xFF;           // 1 byte? take lowest 8 bits
        else if (size == 2) v = v & 0xFFFF;         // 2 bytes? take lowest 16 bits

        mem_writes[num_mem_writes].addr = addr;
        mem_writes[num_mem_writes].val  = v;
        mem_writes[num_mem_writes].size = size;
        num_mem_writes++;
    }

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
    r[13] = (read_mem(0, 4) & 0xFFFFFFFC);                  /* initial sp   */ // clear bits 0 and 1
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

    case 0x13: std::printf("0x%08X", r[0]); break;      /* PUTHEX*/
    case 0x14: {                                 /* GETCHAR*/
        int ch = std::getchar();            // getchar reutrns 0 to 255 for characters, and -1 to flag end of file (the constant EOF)
        if (ch == EOF) {
            r[0] = -1;
        } else {
            r[0] = ch;
        }
        break;
    }
    case 0x15: {                                 /* GETINT */
        long long val = 0;                          
        if (std::scanf("%lld", &val) == 1) {
            r[0] = static_cast<uint32_t>(val);      // cast to take the lowest 32 bits
        } else {
            r[0] = 0;
        }

        // note: some edge cases are not covered such -x or +x, or when the value is more than 64 bit

        break;
    }
    /* TODO: the other services in section 5 of the handout */
    default:   fault("UNDEFINED");
    }
}

/* Execute one instruction. r[15] holds the address of the current
   instruction; an instruction that reads pc must see r[15] + 4. */

void write_trace(uint32_t pc, uint32_t hw, uint32_t hw2, bool is_32bit, const uint32_t old_r[16])
{
    if (!trace_fp) return;      // return if no trace file

    if (is_32bit)
        std::fprintf(trace_fp, "%08x %04x%04x", pc, hw, hw2);       // for the 32 bit instructions
    else
        std::fprintf(trace_fp, "%08x %04x", pc, hw);    // other instructions

    for (int i = 0; i < 15; i++) {      // this loop checks the status of the regs, prints any changed reg.
        if (r[i] != old_r[i]) {
            if (i == 13)      std::fprintf(trace_fp, " sp=%08x", r[i]);    
            else if (i == 14) std::fprintf(trace_fp, " lr=%08x", r[i]);
            else              std::fprintf(trace_fp, " r%d=%08x", i, r[i]);
        }
    }

    // old method of tracing sp

    // if (r[13] < old_r[13]) {
    //     for (uint32_t addr = r[13]; addr < old_r[13]; addr += 4) {
    //         std::fprintf(trace_fp, " [%08x]=%08x", addr, read_mem(addr, 4));        // this loop prints the status of the stack pointer
    //     }
    // }

    // new method using mem_writes array and write_mem() function, tracking each write 

    // Sort memory writes by ascending address before printing
    for (int i = 0; i < num_mem_writes - 1; i++) {
        for (int j = 0; j < num_mem_writes - 1 - i; j++) {
            if (mem_writes[j].addr > mem_writes[j + 1].addr) {
                MemWrite tmp = mem_writes[j];
                mem_writes[j] = mem_writes[j + 1];
                mem_writes[j + 1] = tmp;
            }
        }
    }

    for (int i = 0; i < num_mem_writes; i++) {
        if (mem_writes[i].size == 1)
            std::fprintf(trace_fp, " [%08x]=%02x", mem_writes[i].addr, mem_writes[i].val);
        else if (mem_writes[i].size == 2)
            std::fprintf(trace_fp, " [%08x]=%04x", mem_writes[i].addr, mem_writes[i].val);
        else
            std::fprintf(trace_fp, " [%08x]=%08x", mem_writes[i].addr, mem_writes[i].val);
    }


    std::fprintf(trace_fp, " NZCV=%d%d%d%d\n", N, Z, C, V);     // print the values of the flags 
    //std::fflush(trace_fp);      // it is needed because SVC such as EXIT exits immediately without going to main, flushing before the exit is safe
}
void step()
{



    uint32_t pc = r[15];
    uint32_t hw = read_mem(pc, 2);
    uint32_t hw2 = 0;
    bool is_32bit = false;
    uint32_t next = pc + 2;


    num_mem_writes = 0;     // resetting number of writes
    uint32_t old_regs[16];
    std::memcpy(old_regs, r, sizeof(r));

    if ((hw >> 11) >= 0x1D) {                     /* 11101, 11110, 11111: 32-bit */
        is_32bit = true;
        hw2 = read_mem(pc + 2, 2);
        (void)hw2;      // check this
        next = pc + 4;
        fault("UNDEFINED");      
        
        /* TODO: BL, from hw and hw2 */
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
        int imm = hw & 0xFF;
        if (imm == 0x00) {                      // check if it is EXIT to be able to write the trace line before the program exits
            r[15] = next;                           
            write_trace(pc, hw, hw2, is_32bit, old_regs);
            instret++;
            if (trace_fp) std::fclose(trace_fp);
            std::exit(r[0] & 0xFF);
    }
        svc(imm);
    }
    /* TODO: the other instructions in section 4 of the handout */
    else {
        fault("UNDEFINED");
    }

    r[15] = next;
    write_trace(pc, hw, hw2, is_32bit, old_regs);
    instret++;
    /* TODO: write a trace line here when --trace is given (section 6) */


}

// this function parses the arguments from the command line

void parse_options(int argc, char** argv)           // member C, i put the parsing in a function for clarity
{
        for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--disasm")) {
            dis_asm = true;
        }
        else if (!std::strcmp(argv[i], "--trace")) {
            if (++i >= argc || std::strncmp(argv[i], "--", 2) == 0) { std::fprintf(stderr, "missing argument for --trace\n"); std::exit(2); }  
            // (++i >= argc) incremnet i then check if there is no argument after option
            // (std::strncmp(argv[i], "--", 2) == 0) checks if the argument after the current option is not another option
            trace_file = argv[i];
        }
        else if (!std::strcmp(argv[i], "--max-instr")) {
            if (++i >= argc || std::strncmp(argv[i], "--", 2) == 0) { std::fprintf(stderr, "missing argument for --max-instr\n"); std::exit(2); }
            max_instr = std::strtoull(argv[i], nullptr, 0);
        }
        else if (!std::strcmp(argv[i], "--seed")) {
            if (++i >= argc || std::strncmp(argv[i], "--", 2) == 0) { std::fprintf(stderr, "missing argument for --seed\n"); std::exit(2); }
            seed = static_cast<uint32_t>(std::strtoull(argv[i], nullptr, 0));
        }
        else if (!std::strcmp(argv[i], "--cpu")) {
            if (++i >= argc  || std::strncmp(argv[i], "--", 2) == 0 || (std::strcmp(argv[i], "m0") && std::strcmp(argv[i], "m0plus")))
                { std::fprintf(stderr, "missing argument for --cpu\n"); std::exit(2); }
            cpu = argv[i];
        }
        else if (std::strncmp(argv[i], "--", 2) == 0) {
            std::fprintf(stderr, "unknown argument %s\n", argv[i]);
            std::exit(2);
        }
        else if (!program) {
            program = argv[i];
        }
        else {
            std::fprintf(stderr, "usage: %s [OPTIONS] PROGRAM\n", argv[0]);
            std::exit(2);
        }
        }


    if (!program) {
        std::fprintf(stderr, "usage: %s PROGRAM\n", argv[0]); 
        std::exit(2);
    }

}

} // namespace

int main(int argc, char **argv)
{
    parse_options(argc, argv);

    load_dump(program);
    if (dis_asm) return 0;          // Ibrahim part goes here, disassembler

    if (trace_file) {
        trace_fp = std::fopen(trace_file, "w");
        if (!trace_fp) {
            std::perror(trace_file);
            return 2;
        }
    }

    reset();
    for (;;) {
        if (instret >= max_instr) {
            std::fprintf(stderr, "LIMIT at pc=0x%08x\n", r[15]);
            std::exit(254);
        }
        step();
    }
}

/* iss.cpp -- CSCE 2303 Cortex-M0 simulator skeleton (C++ port).
   Build: g++ -std=c++17 -O2 -Wall -o iss iss.cpp      Run: ./iss prog.dump 
   Run Pyhton Tests: python3 public-tests/run_tests.py --iss "./iss" */

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <array>
#include <string>
#include <cinttypes>
//newlly added 
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>

#endif
namespace {

constexpr std::uint32_t ROM_BASE = 0x00000000u;
constexpr std::uint32_t ROM_SIZE = 1u << 20;   // 1 MB
constexpr std::uint32_t RAM_BASE = 0x20000000u;
constexpr std::uint32_t RAM_SIZE = 256u << 10; // 256 KB
constexpr std::uint64_t MAX_INSTR = 100000000ull;

std::array<uint8_t, ROM_SIZE> rom{};
std::array<uint8_t, RAM_SIZE> ram{};
uint32_t r[16];                    /* r[13] = sp, r[14] = lr, r[15] = pc */
int      N, Z, C, V;               /* the APSR flags */
uint64_t instret;

// Parsing options (Member C):

bool dis_asm = 0;
const char* trace_file = NULL;
std::FILE* trace_fp = nullptr;
bool trace_active = 0;          // this is for the TRACE_ON / TRACE_OFF services. 
bool trace_enabled = false;
uint64_t max_instr = MAX_INSTR;
uint32_t seed = 2463534242;
const char* cpu = "m0";
const char* program = NULL;


uint64_t cycles = 0;
int step_mem_accesses = 0;

struct MemWrite {           // to trace memory writes effecitvely
    uint32_t addr;  
    uint32_t val;
    int size;
};

MemWrite mem_writes[16];   
int num_mem_writes = 0;






uint32_t text_start = 0;
uint32_t text_end = 0;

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

    if (trace_fp && trace_enabled&&num_mem_writes < 16) {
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

    bool inside_text = false;
    bool started = false;

    while (std::fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ') s++;

        std::string text_line(s);
        if (text_line.find("Hex dump of section") == 0)
        {
            inside_text = (text_line.find("'.text'") != std::string::npos);
            continue;
        }

        if (std::strncmp(s, "0x", 2) != 0) continue;     /* headers, blank lines */
        uint32_t addr = static_cast<uint32_t>(std::strtoul(s, &s, 16));

        if (inside_text && !started)
        {
            text_start = addr;
            started = true;
        }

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
        if (inside_text)
        {
            text_end = addr;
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


//it is used to uspdate teh 2 flags, if all zeros to set Z, basically used in ANDS, MOVS inst.
void set_nz(uint32_t x) { N = static_cast<int>(x >> 31); Z = (x == 0); }
//newly added 
//computing 32 bit result and update all four arithmetic flags 
//basice full adder

uint32_t add_with_carry(uint32_t x, uint32_t y, unsigned carry_in){
    const uint64_t wide = static_cast<uint64_t>(x) + y + carry_in; //the full sum
    const uint32_t result = static_cast<uint32_t>(wide); //give the final answer in 32 bit, to pass to set_nz
    set_nz(result);
    //the carry flag if there is (when only we excced the 32 bits)
    C = static_cast<int> (wide >> 32);
    //normal overflow checking and assigning it to the flag V, we could use ternary 
    V = ((((~(x ^ y)) & (x ^ result)) >> 31) != 0) ? 1 : 0;
   return result; //this was missed, <test failed>.
}

//handling reading operand, as given in teh hand out, we +4 for reading r[15]
//instead of doing it manulaly every time
uint32_t read_operand(unsigned reg){
    if(reg == 15)
        return r[15] + 4u;
    return r[reg];
}

//hvnkds 

//writing the reult computed by add and mov to the corresponding register
//that handle when teh destination reg are either pc od sp
void write_alu_result(unsigned reg, uint32_t value, uint32_t &next){
    if(reg == 15) next = value & ~1u; //we just clear the lowest bit
    else if(reg == 13) r[13] = value & ~3u; //we just clear the lowest 2 bits
    else r[reg] = value;
}



//conert to signed offset!?
int32_t signed_field(uint32_t value, unsigned bits){
    const uint32_t sign = 1u << (bits-1); //we need to check teh sign bit of teh curr val
    if(value & sign) //if the val in +ve we return teh val as is, else we su to get the correct negative vl 
        return static_cast<int32_t>(value) - static_cast<int32_t>(1u<<bits);
    return static_cast<int32_t>(value);
}


//handing the branching, using flags if branch is taen or not
//it tells teh simulateor eitehr to take the branch 
//NEEDS BETTER CLARIFICATION <YA YOUSTINA>
bool condition_passed(unsigned cond){
     switch(cond){
        case 0x0: return Z;  //beq
        case 0x1: return !Z; //bne
        case 0x2: return C;  //bgeu
        case 0x3: return !C; //bltu
        case 0x4: return N;  //if negative
        case 0x5: return !N; //if +ve or zero
        case 0x6: return V;  //signed overflow
        case 0x7: return !V; //no overflow
        case 0x8: return C && !Z; //i need to re understand it
        case 0x9: return !C || Z; //i need to re understand it
        case 0xA: return N == V;  //bge signed
        case 0xB: return N != V; //blt signed 
        case 0xC: return !Z && N == V;  //bgt signed 
        case 0xD: return Z || N != V;   //ble signed 
        default:  return false;
    }
}

//ready to explain up to here 
//shift has 4 values here
enum shift { Lsl, Lsr, Asr, Ror }; //left, right, 

uint32_t shift_with_flags(shift kind, uint32_t value, unsigned amount){
    if(amount == 0) {
        set_nz(value);
        return value;}

    uint32_t result = 0;
    switch(kind){
        case Lsl:
        C=0;
        if(amount <= 32) C = (value >> (32-amount)) & 1u;  //and is specifically to extract the value afetr the shifting 
        if(amount < 32) result =  value << amount;
        break;

        case Lsr:
        C=0;
        if(amount <= 32) C = (value >> (amount - 1)) & 1u;  //and is specifically to extract the value afetr the shifting 
        if(amount < 32) result =  value >> amount;
        break;
        
        //here we need to save teh shifted part 
        case Asr:{
            const uint32_t sign = value >> 31; //extract the sign bit
            const uint32_t all_ones = 0xffffffffu; //
            if(amount >= 32){
                C = sign;
                if(sign) result = all_ones; 
            } else{
                C = (value >> (amount-1)) & 1u;
                result = value >> amount;
                if(sign) result |= all_ones << (32-amount);
            }
            break;
        }

        case Ror:
        amount = amount%32;
        result = value;
        if(amount !=0) result =(value >> amount)|(value <<(32-amount));
        C = result >> 31;
        break;
    }
    set_nz(result);
    return result;
}


/*
what is left
data processing and branch instructions
some edits inside the step function
*/

// Return false so step() can pass other instructions to the team handlers.
bool execute_member_b(uint32_t hw, uint32_t hw2, uint32_t pc,
                      uint32_t &next, bool &branch_taken)
{
    // BL: two halfwords. Reconstruct the signed 25-bit byte offset.
    if ((hw & 0xF800u) == 0xF000u && (hw2 & 0xD000u) == 0xD000u) {
        const uint32_t s = (hw >> 10) & 1u;
        const uint32_t j1 = (hw2 >> 13) & 1u;
        const uint32_t j2 = (hw2 >> 11) & 1u;
        const uint32_t i1 = 1u ^ (j1 ^ s);
        const uint32_t i2 = 1u ^ (j2 ^ s);
        const uint32_t offset = (s << 24) | (i1 << 23) | (i2 << 22) |
                                ((hw & 0x3FFu) << 12) |
                                ((hw2 & 0x7FFu) << 1);
        r[14] = (pc + 4u) | 1u;
        next = pc + 4u + signed_field(offset, 25);
        branch_taken = true;
        return true;
    }

    // Immediate LSL, LSR, ASR. LSL #0 also implements low-register MOVS.
    if ((hw & 0xE000u) == 0 && (hw & 0x1800u) != 0x1800u) {
        const unsigned op = (hw >> 11) & 3u;
        const unsigned rm = (hw >> 3) & 7u;
        const unsigned rd = hw & 7u;
        unsigned amount = (hw >> 6) & 31u;

        if (op != 0 && amount == 0) {
            amount = 32;
        }

        const shift kinds[] = {shift::Lsl, shift::Lsr, shift::Asr};
        r[rd] = shift_with_flags(kinds[op], r[rm], amount);
        return true;
    }

    if ((hw & 0xF800u) == 0x1800u) {
        const unsigned rd = hw & 7u;
        const unsigned rn = (hw >> 3) & 7u;
        const unsigned field = (hw >> 6) & 7u;
        const uint32_t rhs = (hw & 0x0400u) ? field : r[field];

        if (hw & 0x0200u) {
            r[rd] = add_with_carry(r[rn], ~rhs, 1);
        } else {
            r[rd] = add_with_carry(r[rn], rhs, 0);
        }
        return true;
    }

    if ((hw & 0xE000u) == 0x2000u) {
        const unsigned rd = (hw >> 8) & 7u;
        const uint32_t imm = hw & 0xFFu;

        switch ((hw >> 11) & 3u) {
        case 0://MOVS
            r[rd] = imm;
            set_nz(r[rd]);
            break;
        case 1://CMP
            add_with_carry(r[rd], ~imm, 1);                   
            break;
        case 2://ADDS
            r[rd] = add_with_carry(r[rd], imm, 0);            
            break;
        case 3://SUBS
            r[rd] = add_with_carry(r[rd], ~imm, 1);          
            break;
        default: break;
        }
        return true;
    }

    if ((hw & 0xFC00u) == 0x4000u) {
        const unsigned rd = hw & 7u;
        const unsigned rm = (hw >> 3) & 7u;
        const uint32_t x = r[rd];
        const uint32_t y = r[rm];
        const unsigned amount = y & 0xFFu;

        switch ((hw >> 6) & 15u) {
        case 0x0: r[rd] = x & y; set_nz(r[rd]); break;//ANDS
        case 0x1: r[rd] = x ^ y; set_nz(r[rd]); break;//EORS
        case 0x2: r[rd] = shift_with_flags(shift::Lsl, x, amount); break;
        case 0x3: r[rd] = shift_with_flags(shift::Lsr, x, amount); break;
        case 0x4: r[rd] = shift_with_flags(shift::Asr, x, amount); break;
        case 0x5: r[rd] = add_with_carry(x, y, C); break;//ADCS
        case 0x6: r[rd] = add_with_carry(x, ~y, C); break;//SBCS
        case 0x7: r[rd] = shift_with_flags(shift::Ror, x, amount); break;
        case 0x8: set_nz(x & y); break;//TST
        case 0x9: r[rd] = add_with_carry(0, ~y, 1); break;// RSBS
        case 0xA: add_with_carry(x, ~y, 1); break;// CMP
        case 0xB: add_with_carry(x, y, 0); break;//CMN
        case 0xC: r[rd] = x | y; set_nz(r[rd]); break;//ORRS
        case 0xD: r[rd] = x * y; set_nz(r[rd]); break;//MULS
        case 0xE: r[rd] = x & ~y; set_nz(r[rd]); break;//BICS
        case 0xF: r[rd] = ~y; set_nz(r[rd]); break;//MVNS
        }
        return true;
    }
// High-register ADD, CMP, MOV and register branches BX/BLX.
    if ((hw & 0xFC00u) == 0x4400u) {
        const unsigned op = (hw >> 8) & 3u;
        const unsigned rd = (hw & 7u) | ((hw >> 4) & 8u);
        const unsigned rm = (hw >> 3) & 15u;
        const uint32_t source = read_operand(rm);

        switch (op) {
        case 0: //ADD                                           
            write_alu_result(rd, read_operand(rd) + source, next);
            branch_taken = (rd == 15);
            break;
        case 1: //CMP                                              
            add_with_carry(read_operand(rd), ~source, 1);
            break;
        case 2:// MOV                                              
            write_alu_result(rd, source, next);
            branch_taken = (rd == 15);
            break;
        case 3:// BX or BLX                                             
            if (hw & 7u) fault("UNDEFINED");
            if ((source & 1u) == 0) fault("INVSTATE");
             // BLX
            if (hw & 0x0080u) r[14] = (pc + 2u) | 1u;                     

            next = source & ~1u;
            branch_taken = true;
            break;
        }
        return true;
    }

    // ADR Rd, label or ADD Rd, SP, #imm. The offset is scaled by four.
    if ((hw & 0xF000u) == 0xA000u) {
        const unsigned rd = (hw >> 8) & 7u;
        const uint32_t base = (hw & 0x0800u) ? r[13] : ((pc + 4u) & ~3u);
        r[rd] = base + ((hw & 0xFFu) << 2);
        return true;
    }

    // ADD SP, #imm or SUB SP, #imm.
    if ((hw & 0xFF00u) == 0xB000u) {
        const uint32_t offset = (hw & 0x7Fu) << 2;
        const uint32_t value = (hw & 0x0080u) ? r[13] - offset
                                              : r[13] + offset;
        write_alu_result(13, value, next);
        return true;
    }
    //cp3 added instructions 
    //SXTH, SXTB, UXTH, UXTB
    if((hw & 0xff00u) == 0xB200u){
        const unsigned rd = hw & 7u; // masking with teh lowest 3 bits (2,0)
        const unsigned rm = (hw >> 3) & 7u; // same idea but we shift the bit we need to the most right
        const uint32_t value = r[rm];
        const uint32_t byte = value & 0xffu; //keed the byte(lowest 8 bit)
        const uint32_t halfword = value & 0xffffu; //same but 16 

        //read the operation, exist in bits 6,7

        int op = (hw>>6) & 3u; //mast the 2 bits of op
        switch(op){
            //sxth
            case 0:
            r[rd] = static_cast<uint32_t>(signed_field(halfword, 16));
            break;
            //sxtb
            case 1:
           r[rd] = static_cast<uint32_t>(signed_field(byte, 8));
            break;
             //uxth
            case 2:
            r[rd] = halfword;
            break;
            //uxtb
            case 3:
            r[rd] = byte;
            break;
        }
        return true;
    }
    //REV implementation 
    if((hw & 0xFFC0u) == 0xBA00u){
        const unsigned rd = hw & 7u; // masking with teh lowest 3 bits (2,0)
        const unsigned rm = (hw >> 3) & 7u; // same idea but we shift the bit we need to the most right
        const uint32_t value = r[rm];
         r[rd] = ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8)
              | ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
        return true; 
    }

    // Conditional B. Condition E is undefined. Condition F is SVC.
    if ((hw & 0xF000u) == 0xD000u) {
        const unsigned cond = (hw >> 8) & 15u;
        if (cond == 0xEu) fault("UNDEFINED");
        if (cond == 0xFu) return false;
        if (condition_passed(cond)) {
            next = pc + 4u + signed_field(hw & 0xFFu, 8) * 2;
            branch_taken = true;
        }
        return true;
    }
    //unconditional B uses a signed 11-bit halfword
    if ((hw & 0xF800u) == 0xE000u) {
        next = pc + 4u + signed_field(hw & 0x7FFu, 11) * 2;
        branch_taken = true;
        return true;
    }
    return false;
}

bool is_mapped_range(uint32_t addr, uint32_t count)     // helper function 
{
    uint64_t start = addr;
    uint64_t end = start + count; 
    if (end > 0x100000000ULL) return false;

    for (uint64_t a = start; a < end; a++) {
        if (!mem_ptr(static_cast<uint32_t>(a))) {
            return false;
        }
    }
    return true;
}


// Member-A, for extension 2.
void dump_mem(uint32_t addr, uint32_t len)
{
    for(uint32_t i = 0; i <len; i++)
    {
        //every 16 bytes we sill start a new row with 8 digit hex address
        if(i % 16 == 0)
        {
            if (i > 0) std::fprintf(stderr, "\n");
            std::fprintf(stderr, "%08x:", addr + i);
        }
        // reading 1 byte and print it as 2 hex digit
        std::fprintf(stderr, " %02x", read_mem(addr + i, 1));
    }

    if(len > 0) std::fprintf(stderr, "\n");
}

//kind of modularity: i combined everything related to member B work(arithemtic and branches if this check point) into a function that is only called by the step()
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
        int ch = std::getchar();

       

        if (ch == EOF) {
            r[0] = -1;
        } else {
            r[0] = ch;
        }
        break;
    }
   case 0x15: { /* GETINT */
        int ch;
        while ((ch = std::getchar()) == ' ' || ch == '\t' || ch == '\n' || ch == '\r');
        bool neg = false;
        if (ch == '+' || ch == '-') {
            neg = (ch == '-');
            ch = std::getchar();
        }
        if (ch < '0' || ch > '9') {
            if (ch != EOF) std::ungetc(ch, stdin);
            r[0] = 0;
            break;
        }
        uint32_t val = 0;
        while (ch >= '0' && ch <= '9') {
            val = val * 10u + static_cast<uint32_t>(ch - '0');
            ch = std::getchar();
        }
        if (ch != EOF) std::ungetc(ch, stdin);
        r[0] = neg ? static_cast<uint32_t>(-static_cast<int32_t>(val)) : val;
        break;
    }

case 0x22: {                      /* READ */
        uint32_t fd    = r[0];
        uint32_t addr  = r[1];
        uint32_t count = r[2];

        if (fd != 0) {                // checking descriptors, only 0 (stdin)
            r[0] = static_cast<uint32_t>(-9);
            break;
        }

        uint8_t temp[256];
        uint32_t total = 0;
        bool error = false;

        while (total < count) {
            uint32_t remaining = count - total;
            uint32_t to_read = (remaining > sizeof(temp)) ? sizeof(temp) : remaining;

            size_t n = std::fread(temp, 1, to_read, stdin);
            if (std::ferror(stdin)) {
                std::clearerr(stdin);
                r[0] = static_cast<uint32_t>(-9);
                error = true;
                break;
            }

            if (n == 0) {             // EOF reached with no new bytes
                break;
            }

            // Check only the n bytes actually read against RAM bounds at addr + total
            for (size_t i = 0; i < n; i++) {
                uint64_t a = static_cast<uint64_t>(addr) + total + i;
                if (a < RAM_BASE || a >= static_cast<uint64_t>(RAM_BASE) + RAM_SIZE) {
                    fault("BUS");
                }
            }

            // Write directly through mem_ptr so the trace log doesn't record it
            uint8_t *dst = mem_ptr(addr + total);
            for (size_t i = 0; i < n; i++) {
                dst[i] = temp[i];
            }

            total += static_cast<uint32_t>(n);

            if (n < to_read) {        // stdin ended before fulfilling the full chunk
                break;
            }
        }

        if (!error) {
            r[0] = total;
        }

        break;
}

    case 0x23: {                         /* WRITE */ 
        uint32_t fd    = r[0];
        uint32_t addr  = r[1];
        uint32_t count = r[2];


        if (fd != 1 && fd != 2) {       // checking descriptors, only 1 (stdout) and 2 (stderr) valid
            r[0] = static_cast<uint32_t>(-9);
            break;
        }

        // if r[2] / count == 0, no memory touched
        if (count == 0) {
            r[0] = 0;
            break;
        }

        // validatig the buffer before writing anything
        if (!is_mapped_range(addr, count)) {
            //r[0] = static_cast<uint32_t>(-9);
            fault("BUS");
            break;
        }


        const uint8_t *buffer = mem_ptr(addr);
        FILE *stream = (fd == 1) ? stdout : stderr; // 1 for stdout 2 for stderr

        // using fwrite to write in the stream

        size_t written = std::fwrite(buffer, 1, count, stream);
        if (written != count || std::ferror(stream)) {     // check if fwrite failed
            std::clearerr(stream);              // clear the error flag
            r[0] = static_cast<uint32_t>(-9);   
            break;
        }

        r[0] = static_cast<uint32_t>(written);      // r[0] number of written bytes
        break;
    }

    case 0x30: {                                    /* INSTRET */
    uint64_t count = instret + 1;   // includes this SVC; step() increments once at end
    r[0] = static_cast<uint32_t>(count);
    r[1] = static_cast<uint32_t>(count >> 32);
    break;
        }
    case 0x31: {                                    /* CYCLES */
        const uint64_t count = cycles + 1; // Include this SVC before step() retires it.
        r[0] = static_cast<uint32_t>(count);
        r[1] = static_cast<uint32_t>(count >> 32);
        break;
    }
    //random number generator, using xorshift32 algorithm
    case 0x32: {                                    /* RAND (xorshift32) */
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        r[0] = seed;
        break;
    }
    case 0x40: {                                        /* DUMP_REGS */
        for (int i = 0; i < 13; i++) {
            std::fprintf(stderr, "r%d=%08x ", i, r[i]);
        }
        std::fprintf(stderr, "sp=%08x lr=%08x pc=%08x NZCV=%d%d%d%d\n",
                     r[13], r[14], r[15], N, Z, C, V);
        break;
        }

   

   
        //newly added for handling build issue, no use for dump_mem
     case 0x41: {  
        dump_mem(r[0], r[1]);
        break;
    }
    case 0x42:
        trace_enabled = true;
        break;
    case 0x43:
        trace_enabled = false;
        break;

        default:   fault("UNDEFINED");
    }
}



const char* reg_name(int r)
{
    const char* names[16] =
    {
        "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7",
        "r8", "r9", "r10", "r11", "r12", "sp", "lr", "pc"
    };
    return (r>= 0 && r < 16) ? names[r] : "?";
    
}

const char* cond_names[14] = 
{
    "eq", "ne", "cs", "cc", "mi", "pl","vs","vc", "hi", "ls", "ge", "lt", "gt" ,"le"
};
//
void disasm()
{
    uint32_t pc = text_start;

    while(pc < text_end)
    {
        uint16_t hw = read_mem(pc, 2);

        // 32-bit BL <label>
        if((hw & 0xF800) == 0xF000 && pc +2 < text_end) // pc +2 is like a guard to not read after text
        {
            uint16_t hw2 = read_mem(pc+2,2);
            if((hw2 & 0xD000) == 0xD000)
            {
                uint32_t S = (hw >> 10) & 0x1;
                uint32_t imm10 = hw & 0X3FF;
                uint32_t J1    = (hw2  >> 13) & 0x1;
                uint32_t J2    = (hw2 >> 11) & 0x1;
                uint32_t imm11 = hw2 & 0x7FF;
                uint32_t I1    = ~(J1 ^ S) & 0x1;
                uint32_t I2    = ~(J2 ^ S ) & 0x1;

                int32_t off = (int32_t) ((S << 24) | (I1 << 23) | (I2 << 22) | (imm10 << 12) | (imm11 << 1)); // int32_t  is guaranteed to be exaclty 32 bit signed.
                if(S) off = off | 0xFE000000; //this will sign extend 25 bits to 32 bits

                uint32_t target = (pc +4 ) +off;
                std::printf("%08x: %04x %04x\tbl\t%x\n", pc, hw, hw2, target);
                pc +=4;
                continue; // to skip pc += 2 at the bottom.

               
            }
        }


        

        if((hw & 0xFE00) == 0x1800) // ADDS <Rd>,<Rn>,<Rm>  T1
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw  >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tadds\t%s, %s, %s\n", pc, hw, reg_name(rd), reg_name(rn), reg_name(rm));
        }

         else if((hw & 0xFF00) == 0x4400) // ADD <Rdn>,<Rm>  T2
        {
            int dn = (hw >> 7) & 0x1;
            int rm = (hw  >> 3) & 0xF;
            int rdn = (dn << 3) | (hw & 0x7);
            std::printf("%08x: %04x     \tadd\t%s, %s\n",   pc, hw, reg_name(rdn), reg_name(rm));
        }

        else if((hw & 0xF800) == 0x3000) //ADDS <Rdn>, #<imm8>
        {
            int rdn = (hw >> 8) & 0x7;
            int imm8 = hw & 0xFF;
            std::printf("%08x: %04x     \tadds\t%s, #%d\n", pc, hw, reg_name(rdn), imm8);
        }
        
        else if((hw & 0xFE00) == 0x1C00) // ADDS <Rd>, <Rn>, #<imm3>
        {
            int imm3 = (hw >> 6) & 0x7;
            int rn = (hw  >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tadds\t%s, %s, #%d\n",   pc, hw, reg_name(rd), reg_name(rn), imm3);
        }
        
        else if ((hw & 0xF800) == 0xA800) // ADD <Rd>, SP, #<imm8>
         {
          int rd   = (hw >> 8) & 0x7;             
          int imm8 = (hw & 0xFF) << 2;           
          std::printf("%08x: %04x     \tadd\t%s, sp, #%d\n",   pc, hw, reg_name(rd), imm8);
       }

        else if ((hw & 0xFF80) == 0xB000) //ADD SP, SP, #<imm7> T2
         {
         int imm7 = (hw & 0x7F) << 2;          
         std::printf("%08x: %04x     \tadd\tsp, #%d\n",    pc, hw, imm7);
        }


        else if ((hw & 0xF800) == 0xA000)// ADR <Rd>, <label> / ADD <Rd>, PC, #<imm8>
        {
         int rd   = (hw >> 8) & 0x7;            
         int imm8 = (hw & 0xFF) << 2;            
         std::printf("%08x: %04x     \tadd\t%s, pc, #%d\n",   pc, hw, reg_name(rd), imm8);
         }


         else if((hw & 0xFE00) == 0x1E00) // 1. SUBS <Rd>, <Rn>, #<imm3> T1
         {
            int imm3 = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rd = (hw & 0x7);
            std::printf("%08x: %04x     \tsubs\t%s, %s, #%d\n", pc, hw, reg_name(rd), reg_name(rn), imm3);
         }
         
        
         else if((hw & 0xF800) == 0x3800)  //  SUBS <Rdn>, #<imm8>
         {
            int rdn = (hw >> 8) & 0x7;
            int imm8 = hw & 0xFF;
            std::printf("%08x: %04x     \tsubs\t%s, #%d\n",   pc, hw, reg_name(rdn), imm8);
         }

         else if ((hw & 0xFE00) == 0x1A00)  // SUBS <Rd>, <Rn>, <Rm>
         {
            int rm = (hw >> 6) & 0x7;      
            int rn = (hw >> 3) & 0x7;       
            int rd = hw & 0x7;          
            std::printf("%08x: %04x     \tsubs\t%s, %s, %s\n", pc, hw, reg_name(rd), reg_name(rn), reg_name(rm));
        }
         
        else if ((hw  & 0xFF80) == 0xB080) // SUB SP, SP, #<imm7>
        {
            int imm7 = (hw & 0x7F) << 2;
            std::printf("%08x: %04x     \tsub\tsp, #%d\n",  pc, hw, imm7);
        }


       else if((hw & 0xF800) == 0x0000) // LSLS <Rd>, <Rm>, #<imm5>
       {
        int imm5 = (hw >> 6) & 0x1F;
        int rm = (hw >> 3) & 0x7;
        int rd = hw &0x7;
        if(imm5 ==0)
        {
                std::printf("%08x: %04x     \tmovs\t%s, %s\n",pc, hw, reg_name(rd), reg_name(rm));
        }
        else
        {
            std::printf("%08x: %04x     \tlsls\t%s, %s, #%d\n",pc, hw, reg_name(rd), reg_name(rm), imm5);
        }
        
       }

       else if ((hw & 0xF800) == 0x0800) // LSRS <Rd>, <Rm>, #<imm5>
       {
        int imm5 = (hw >> 6) & 0x1F; 
        int sh   = (imm5 == 0) ? 32 : imm5;
        int rm =  (hw >> 3) & 0x7;
        int rd = hw & 0x7;
       std::printf("%08x: %04x     \tlsrs\t%s, %s, #%d\n", pc, hw, reg_name(rd), reg_name(rm), sh);
       }

       else if ((hw & 0xFFC0) == 0x4100) // ASRS <Rdn>, <Rm>
       {
        int rm = (hw >> 3) & 0x7;
        int rdn = hw & 0x7;
        std::printf("%08x: %04x     \tasrs\t%s, %s\n",  pc, hw, reg_name(rdn), reg_name(rm));
       }


       else if((hw & 0xF800) == 0x1000)  // ASRS <Rd>, <Rm>, #<imm5>
        {
            int imm5 = (hw >> 6) & 0x1F;
            int shift= (imm5 == 0 ) ? 32 : imm5;
            int rm = (hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tasrs\t%s, %s, #%d\n", pc, hw, reg_name(rd), reg_name(rm), shift);
        }


        else if((hw & 0xFFC0) == 0x4080) // LSLS <Rdn>, <Rm>

        {
            int rm = (hw >> 3) & 0x7;
            int rdn = hw & 0x7;
            std::printf("%08x: %04x     \tlsls\t%s, %s\n", pc, hw, reg_name(rdn), reg_name(rm));
        }
        

        else if((hw & 0xFFC0) == 0x40C0) // LSRS <Rdn>, <Rm>
        {
            int rm = (hw >> 3) & 0x7;
            int rdn = hw & 0x7;
            std::printf("%08x: %04x     \tlsrs\t%s, %s\n", pc, hw, reg_name(rdn), reg_name(rm));
        }


        else if ((hw & 0xF800) == 0xE000) // B <label> (unconditional)
        {
          int32_t off = hw & 0x7FF;
           if (off & 0x400) off -= 0x800; // sign-extend 11 bits
          uint32_t target = (pc + 4) + (off * 2);
          std::printf("%08x: %04x     \tb\t%x\n", pc, hw, target);
        }


       else if ((hw & 0xFFC0) == 0x43C0)  // MVNS <Rd>, <Rm>
        {
         int rm = (hw >> 3) & 0x7;       
         int rd = hw & 0x7;           
          std::printf("%08x: %04x     \tmvns\t%s, %s\n",pc, hw, reg_name(rd), reg_name(rm));
         }

         else if ((hw & 0xFFC0) == 0x4000)  // ANDS <Rdn>, <Rm>
         {
            int rm = (hw >> 3) & 0x7;
            int rdn = hw& 0x7;
            std::printf("%08x: %04x     \tands\t%s, %s\n", pc, hw, reg_name(rdn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x4300) //ORRS <Rdn>, <Rm>
         {
            int rm= (hw >> 3 ) & 0x7;
            int rdn = hw & 0x7;
            std::printf("%08x: %04x     \torrs\t%s, %s\n",pc, hw, reg_name(rdn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x4040) //EORS <Rdn>, <Rm>
         {
            int rm = (hw >> 3) & 0x7;
            int rdn = hw & 0x7;
            std::printf ("%08x: %04x     \teors\t%s, %s\n", pc, hw, reg_name(rdn), reg_name(rm));

         }

         else if((hw & 0xFFC0) == 0x4340) // MULS <Rdm>, <Rn>, <Rdm>
         {
            int rn = (hw >> 3) & 0x7;
            int rdm = hw & 0x7;
            std::printf("%08x: %04x     \tmuls\t%s, %s\n",pc, hw, reg_name(rdm), reg_name(rn));
         }


         else if ((hw & 0xFFC0) == 0x4140) // ADCS <Rdn>, <Rm>
         {
            int rm = (hw >> 3) & 0x7;
            int rdn = hw & 0x7;
            std::printf("%08x: %04x     \tadcs\t%s, %s\n",pc, hw, reg_name(rdn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x4180) // SBCS <Rdn>, <Rm>

         {
            int rm = (hw  >> 3) & 0x7;
            int rdn = hw & 0x7;
            std::printf("%08x: %04x     \tsbcs\t%s, %s\n", pc, hw, reg_name(rdn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x4240) // RSBS <Rd>, <Rn>
         {
            int rn = (hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tnegs\t%s, %s\n",pc, hw, reg_name(rd), reg_name(rn));
         }
 
         else if((hw & 0xFFC0) == 0x4380)  // BICS <Rdn>, <Rm>
         {
            int rm = (hw  >> 3) & 0x7;
            int rdn = hw & 0x7;
            std::printf("%08x: %04x     \tbics\t%s, %s\n",pc, hw, reg_name(rdn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x4200) //TST <Rn>, <Rm>  computes Rn & Rm and updates N and Z flags
         {
            int rm = (hw >> 3) & 0x7;
            int rn = hw & 0x7;
            std::printf("%08x: %04x     \ttst\t%s, %s\n", pc, hw, reg_name(rn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x42C0) //CMN <Rn>, <Rm>
         {
            int rm = (hw >> 3) & 0x7;
            int rn = hw & 0x7;
            std::printf("%08x: %04x     \tcmn\t%s, %s\n",pc, hw, reg_name(rn), reg_name(rm));
         }

         else if((hw & 0xFFC0) == 0x41C0) // RORS <Rdn>, <Rm>
         {
            int rm = (hw >> 3) & 0x7;
            int rdn = hw &0x7;
            std::printf("%08x: %04x     \trors\t%s, %s\n", pc, hw, reg_name(rdn), reg_name(rm));
         }

        else if ((hw & 0xFFC0) == 0x4280) // CMP <Rn>, <Rm>
        {
            int rm = (hw >> 3) & 7;
            int rn = hw & 7;
            std::printf("%08x: %04x     \tcmp\t%s, %s\n", pc, hw, reg_name(rn), reg_name(rm));

        } 

        else if((hw & 0xFF00) == 0x4500) // CMP <Rn>, <Rm> (T2 high registers)
        {
             int n  = (hw >> 7) & 0x1;
             int rm = (hw >> 3) & 0xF;
             int rn = (n << 3) | (hw & 0x7);
            std::printf("%08x: %04x     \tcmp\t%s, %s\n", pc, hw, reg_name(rn), reg_name(rm));
        }
        
        
        else if((hw & 0xFFC0) == 0xB200 ) // SXTH <Rd>, <Rm>
        {
            int rm = (hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tsxth\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));
        }

        else if((hw & 0xFFC0) == 0xB240)  // SXTB <Rd>, <Rm>
        {
            int rm = ( hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tsxtb\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));

        }

        else if((hw & 0xFFC0) == 0xB2C0) // UXTB <Rd>, <Rm>
        {
            int rm = (hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tuxtb\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));
        }

        else if((hw & 0xFFC0) == 0xBA00) // REV <Rd>, <Rm>
        {
            int rm = (hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \trev\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));
        }

        else if((hw & 0xF800) == 0x6800) // LDR <Rt>, [<Rn>, #<imm5>] 
        {
            int imm5 = ((hw >> 6) & 0x1F) << 2;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tldr\t%s, [%s, #%d]\n", pc, hw, reg_name(rt), reg_name(rn), imm5);
        }

        else if((hw & 0xF800) == 0x9800)  // LDR <Rt>, [SP, #<imm8>]
        {
            int rt = (hw >> 8) & 0x7;
            int imm8 = (hw & 0xFF) << 2;
            std::printf("%08x: %04x     \tldr\t%s, [sp, #%d]\n", pc, hw, reg_name(rt), imm8);
        }

        else if ((hw & 0xFE00) == 0x5800) // LDR <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >>3) & 0x7;
            int rt = hw & 0x7;;
            std::printf("%08x: %04x     \tldr\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));
        }

        else if ((hw & 0xFE00) == 0x5A00) // LDRH <Rt>, [<Rn>, <Rm>] (register offset)
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tldrh\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));
        }

        else if ((hw & 0xFE00) == 0x5C00) // LDRB <Rt>, [<Rn>, <Rm>] 
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tldrb\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));
        }

        else if((hw & 0xF800) == 0x8800)  // LDRH <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = ((hw >> 6) & 0x1F ) << 1;
            int rn   = (hw >> 3) & 0x7;
            int rt   = hw & 0x7;

            std::printf("%08x: %04x     \tldrh\t%s, [%s, #%d]\n", pc, hw, reg_name(rt), reg_name(rn), imm5);
        }

        
        else if ((hw & 0xF800) == 0x4800) // LDR <Rt>, [PC, #<imm8>]
        {
            int rt   = (hw >> 8) & 0x7;
            int imm8 = (hw & 0xFF) << 2;
            std::printf("%08x: %04x     \tldr\t%s, [pc, #%d]\n", pc, hw, reg_name(rt), imm8);
        }

        else if((hw & 0xFE00) == 0x5600)  // LDRSB <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tldrsb\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));

        }



        else if((hw & 0xFE00) == 0x5E00)  // LDRSH <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw &0x7;
            std::printf("%08x: %04x     \tldrsh\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));

        }

        else if((hw & 0xFFC0) == 0xB280)  // UXTH <Rd>, <Rm>
        {
            int rm = (hw >> 3) & 0x7;
            int rd = hw & 0x7;
            std::printf("%08x: %04x     \tuxth\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));

        }


        else if((hw & 0xFF87) == 0x4780)  // BLX <Rm>
        {
            int rm   = (hw >> 3) & 0xF;
            std::printf("%08x: %04x     \tblx\t%s\n", pc, hw, reg_name(rm));
        }
        

        else if((hw & 0xFF00) == 0xDF00)  // SVC #<imm8>
        {
            int imm8 = hw & 0xFF;
            std::printf("%08x: %04x     \tsvc\t%d\n", pc, hw, imm8);
        }

        else if (hw == 0xBF00) // NOP
        {
            std::printf("%08x: %04x     \tnop\n", pc, hw);
        }


        else if((hw & 0xF800) == 0x6000) // STR <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = ((hw >> 6) & 0x1F) << 2;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tstr\t%s, [%s, #%d]\n", pc, hw, reg_name(rt), reg_name(rn), imm5);
        }


        else if ((hw & 0xF800) == 0x9000) // STR <Rt>, [SP, #<imm8>] 
        {
          int rt   = (hw >> 8) & 0x7;
          int imm8 = (hw & 0xFF) << 2;
          std::printf("%08x: %04x     \tstr\t%s, [sp, #%d]\n", pc, hw, reg_name(rt), imm8);
        }

        else if ((hw & 0xFE00) == 0x5000) // STR <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tstr\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));
        } 


        else if((hw & 0xF800) == 0x8000)  // STRH <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = ((hw  >> 6) & 0x1F) << 1;
            int rn   = (hw >> 3 ) & 0x7;
            int rt   = hw & 0x7;
            std::printf("%08x: %04x      \tstrh\t%s, [%s, #%d]\n", pc, hw, reg_name(rt), reg_name(rn), imm5);
        }

        else if ((hw & 0xFE00) == 0x5200)  // STRH <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) &  0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tstrh\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));
        }


        else if ((hw & 0xF800) == 0x7000) // STRB <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = (hw >> 6) & 0x1F;
            int rn   = (hw >> 3) & 0x7;
            int rt   = hw & 0x7;
            std::printf("%08x: %04x     \tstrb\t%s, [%s, #%d]\n", pc, hw, reg_name(rt), reg_name(rn), imm5);
        }

        else if((hw & 0xFE00) == 0x5400)  // STRB <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            std::printf("%08x: %04x     \tstrb\t%s, [%s, %s]\n", pc, hw, reg_name(rt), reg_name(rn), reg_name(rm));
        }

        else if((hw &0xFE00) == 0xB400)  // PUSH <registers>
        {
                std::printf("%08x: %04x     \tpush\t{", pc, hw);
                bool first = true;
                for(int i =0 ; i < 8; i++) // The list register is 8 bits, so if a bit is one this means prints that register.
                {
                    if(hw & ( 1 << i))
                    {
                        std::printf("%s%s", first ? "" : ", ", reg_name(i));
                        first = false;
                    }
                }

                if(hw & (1<<8)) // this is for bit number M, if it is one print lr if zero dont.
                {
                    std::printf("%slr", first ? "" : ", ");
                }
                std::printf("}\n");

        }

        else if((hw & 0xFE00) == 0xBC00) // POP {<registers>}
        {
                std::printf("%08x: %04x     \tpop\t{", pc, hw);
                bool first = true;
                for (int i = 0; i < 8; i++) 
                {
                if (hw & (1 << i)) 
                   {
                    std::printf("%s%s", first ? "" : ", ", reg_name(i));
                    first = false;
                   }
                }

            if (hw & (1 << 8)) { 
                std::printf("%spc", first ? "" : ", ");
            }
            std::printf("}\n");
        }

        else if((hw & 0xF800) == 0xC000)// STMIA <Rn>!, {<registers>}
        {
            int rn = (hw  >> 8) & 0x7;
            std::printf("%08x: %04x     \tstmia\t%s!, {", pc, hw, reg_name(rn));
            bool first = true;
           for (int i = 0; i < 8; i++)
            {
                 if (hw & (1 << i)) 
                 {
                 std::printf("%s%s", first ? "" : ", ", reg_name(i));
                 first = false;
                }
            }
              std::printf("}\n");
        }

        else if((hw & 0xF800) == 0xC800)  // LDMIA <Rn>!, {<registers>}
        {
            int rn = (hw >> 8) & 0x7;
            bool W = !(hw  & ( 1 << rn));
            std::printf("%08x: %04x     \tldmia\t%s%s, {", pc, hw, reg_name(rn), W ? "!" : "");
             bool first = true;
             for (int i = 0; i < 8; i++)
              {
                  if (hw & (1 << i))
                   {
                  std::printf("%s%s", first ? "" : ", ", reg_name(i));
                  first = false;
                  }
              }
              std::printf("}\n");
        }

        else if ((hw & 0xF800) == 0x2800) // CMP <Rn>, #<imm8>
        {
            int rn = (hw >> 8) & 7;
            int imm8 = hw & 0xFF;
            std::printf("%08x: %04x     \tcmp\t%s, #%d\n", pc, hw, reg_name(rn), imm8);
        }

        else if ((hw & 0xF800) == 0x7800) // LDRB <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = (hw  >> 6) & 0x1F;
            int rn = (hw  >> 3) & 7;
            int rt = hw & 7;
            std::printf("%08x: %04x     \tldrb\t%s, [%s, #%d]\n", pc, hw, reg_name(rt), reg_name(rn), imm5);
        }


        else if ((hw & 0xFF00) == 0x4600) // MOV <Rd>, <Rm>
        {
            int d = (hw >> 7) & 1; // d = 0 means low registers r0-r7, d = 1 means high registers r8-r15
            int rm = (hw >> 3) & 0xF; 
            int rd = (d << 3) | (hw & 7);
            if(rd == 8 && rm ==8)
            {
                std::printf("%08x: %04x     \tnop\n", pc, hw);
            }
            else
            {
                std::printf("%08x: %04x     \tmov\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));
        
            }
        }

        else if((hw & 0xF800) == 0x2000) // MOVS <Rd>, #<imm8>
        {
            int rd = (hw >> 8) & 0x7;
            int imm8 = hw & 0xFF;
            std::printf("%08x: %04x     \tmovs\t%s, #%d\n", pc, hw, reg_name(rd), imm8);
        }

        else if (( hw & 0xFF87) == 0x4700) // BX <Rm>
        {
            int rm = (hw >> 3) & 0xF;
            std::printf("%08x: %04x      \tbx\t%s\n", pc, hw, reg_name(rm));

        }   

        else if( (hw & 0xF000) == 0xD000 && ((hw >> 8) & 0xF) < 14) // B<cond> <lable>
        {

            int cond = (hw >> 8) & 0xF;
            int32_t off = hw & 0xFF;
            if(off & 0x80) off =  off - 0x100; //if bit 7 is 1 , then off is a negative 8_bit two's complemented, so we subtract 0x100 to make it in its tru negative value.
            uint32_t target = pc +4 + (off*2);
            std::printf("%08x: %04x     \tb%s\t%x\n", pc, hw, cond_names[cond], target);
        }


        
        else
        {
            std::printf("%08x: %04x     \t.short\t0x%04x\n", pc, hw, hw);

        }

            pc +=2;

        



    

    }
}




/* Execute one instruction. r[15] holds the address of the current
   instruction; an instruction that reads pc must see r[15] + 4. */

void write_trace(uint32_t pc, uint32_t hw, uint32_t hw2, bool is_32bit, const uint32_t old_r[16])
{
    if (!trace_fp || !trace_enabled) return;      // return if no trace file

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

    step_mem_accesses = 0; // resetting memory accesses
    uint32_t pc = r[15];
    uint32_t hw = read_mem(pc, 2);
    uint32_t hw2 = 0;
    bool is_32bit = false;
    bool branch_taken = false;
    uint32_t next = pc + 2;


    num_mem_writes = 0;     // resetting number of writes
    uint32_t old_regs[16];
    std::memcpy(old_regs, r, sizeof(r));

   

    if ((hw >> 11) >= 0x1D) {                     /* 32-bit instructions (e.g., BL) */
        is_32bit = true;
        hw2 = read_mem(pc + 2, 2);
        next = pc + 4;
        if (!execute_member_b(hw, hw2, pc, next, branch_taken)) {
            fault("UNDEFINED");
        }
    }
    else if (execute_member_b(hw, hw2, pc, next, branch_taken)) {}


    else if ((hw & 0xF800) == 0x2000) {           /* MOVS Rd, #imm8 */
        int rd = (hw >> 8) & 7;
        r[rd] = hw & 0xFF;
        set_nz(r[rd]);
    }

    else if ((hw & 0xFF00) == 0xDF00) {           /* SVC #imm8 */
        int imm = hw & 0xFF;
        if (imm == 0x00) {                      // check if it is EXIT to be able to write the trace line before the program exits
            r[15] = next;
            if (trace_fp && trace_enabled)                           
                write_trace(pc, hw, hw2, is_32bit, old_regs);
            instret++;
            cycles++;
            if (trace_fp) std::fclose(trace_fp);
            std::exit(r[0] & 0xFF);
    }
        svc(imm);
    }


    else if((hw & 0xF800) == 0x6800) // LDR <Rt>, [<Rn>, #<imm5>] 
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F) << 2;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            r[rt] = read_mem(r[rn] + imm5, 4);
            step_mem_accesses++;
        }


    
        else if ((hw & 0xFE00) == 0x5800) // LDR <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >>3) & 0x7;
            int rt = hw & 0x7;;
            r[rt] = read_mem(r[rn] +r[rm], 4);
            step_mem_accesses++;
        }


        
        else if((hw & 0xF800) == 0x9800)  // LDR <Rt>, [SP, #<imm8>]
        {
            int rt = (hw >> 8) & 0x7;
            uint32_t imm8 = (hw & 0xFF) << 2; // to match the r[13] which is also uint32
            r[rt] = read_mem(r[13] +imm8, 4);
            step_mem_accesses++;
        }


         
        else if ((hw & 0xF800) == 0x4800) // LDR <Rt>, [PC, #<imm8>]
        {
            int rt   = (hw >> 8) & 0x7;
            uint32_t imm8 = (hw & 0xFF) << 2;
            uint32_t base = ((pc+4) /4) *4;  //this is to align the address
            r[rt] = read_mem(base+imm8, 4); // it does not read an instruction
            step_mem_accesses++;
           
        }
        
        else if ((hw & 0xFE00) == 0x5C00) // LDRB <Rt>, [<Rn>, <Rm>] 
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            r[rt] = read_mem(r[rn] + r[rm], 1);
            step_mem_accesses++;
        }

        
        else if ((hw & 0xF800) == 0x7800) // LDRB <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = (hw  >> 6) & 0x1F;
            int rn = (hw  >> 3) & 7;
            int rt = hw & 7;
            r[rt] = read_mem(r[rn] + imm5,1);
            step_mem_accesses++;
        }

        
        else if ((hw & 0xFE00) == 0x5A00) // LDRH <Rt>, [<Rn>, <Rm>] 
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            r[rt] = read_mem(r[rn] + r[rm], 2);
            step_mem_accesses++;
        }


        
        else if((hw & 0xF800) == 0x8800)  // LDRH <Rt>, [<Rn>, #<imm5>]
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F ) << 1;
            int rn   = (hw >> 3) & 0x7;
            int rt   = hw & 0x7;
            r[rt] = read_mem(r[rn] +imm5,2);
            step_mem_accesses++;
          
        }

        else if((hw & 0xFE00) == 0x5600) // LDRSB Rt, [Rn, Rm] 
        {
            int rm = (hw >> 6) & 7;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            r[rt] = (int8_t) read_mem(r[rn] + r[rm], 1); // becaseu we want an 1 signed byte, and read_mem return uint32
            step_mem_accesses++;
        }

        else if ((hw & 0xFE00) == 0x5E00)
        {
            int rm = (hw >> 6) & 7;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            r[rt] = (int16_t) read_mem(r[rn] + r[rm], 2);
            step_mem_accesses++;
        }

        else if ((hw & 0xF800) == 0x6000) // STR Rt, [Rn, #imm5]
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F) << 2;
            int rn = (hw >> 3) & 7;
            int rt = hw &7;
            write_mem(r[rn]+imm5, r[rt],4);
            step_mem_accesses++;
        }

        else if((hw & 0xF800) == 0x9000) //STR Rt, [SP, #imm8]
        {
            int rt = (hw >> 8) &7;
            uint32_t imm8 = (hw & 0xFF) << 2;
            write_mem(r[13] + imm8, r[rt], 4);
            step_mem_accesses++;
        }


        else if ((hw & 0xFE00) == 0x5000) // STR Rt, [Rn, Rm]
        {
            int rm = (hw >> 6) &7;
            int rn = (hw >> 3) & 7;
            int rt = hw &7;
            write_mem(r[rn] + r[rm], r[rt], 4);
            step_mem_accesses++;
        }

        else if((hw & 0xF800) == 0x8000) // STRH Rt, [Rn, #imm5]
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F) << 1;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            write_mem(r[rn] + imm5, r[rt] & 0xFFFFu, 2);
            step_mem_accesses++;
        }
        

        else if ((hw & 0xFE00) == 0x5200) // STRH Rt, [Rn, Rm]
        {
            int rm = (hw >>6) & 7;
            int rn = (hw >> 3) & 7;
            int rt =hw & 7;
            write_mem(r[rn]+ r[rm], r[rt] & 0xFFFFu, 2); 
            step_mem_accesses++;
        }

        else if ((hw & 0xF800) == 0x7000) // STRB Rt, [Rn, #imm5]
        {
            uint32_t imm5 = (hw >> 6) & 0x1F;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            write_mem(r[rn] + imm5, r[rt] & 0xFFu, 1);
            step_mem_accesses++;
        }

        else if ((hw & 0xFE00) == 0x5400)  // STRB Rt, [Rn, Rm]
        {
            int rm = (hw >> 6) & 7;
            int rn = (hw >> 3) & 7;
            int rt = hw &7;
            write_mem(r[rn] + r[rm], r[rt] & 0xFFu, 1);
            step_mem_accesses++;
        }

        else if((hw &0xFE00) == 0xB400)  // PUSH <registers>
        {
                
            uint32_t regs = hw & 0x1FFu;
            if (regs ==0) fault ("UNDEFINED");
            
            uint32_t addr = r[13]; // the stack pointer

            if(regs & (1 << 8)) // bit 8 for M = lr. 
            {
                addr = addr -4; // move down the stack 4 bytes
                write_mem(addr, r[14], 4); // save lr to RAM

                step_mem_accesses++;
            }

            for(int i =7; i >=0; i--)
            {
                if(regs & (1 << i)) // is the register selected ?
                {
                    addr = addr -4;
                    write_mem(addr, r[i], 4); 
                    step_mem_accesses++;
                }
            }

            r[13] = addr; // thsi to update the stack pointer to the new top;

        }

        else if((hw & 0xFE00) == 0xBC00) // POP {<registers>}
        {
                uint32_t regs = hw & 0x1FFu;
                if(regs == 0) fault("UNDEFINED");

                uint32_t addr = r[13];

                for(int i =0; i < 8; i++)
                {
                    if(regs & ( 1 << i))
                    {
                        r[i] = read_mem(addr, 4);
                        addr +=4;

                        step_mem_accesses++;
                    }
                }

                if(regs & (1 << 8))
                {
                    uint32_t val = read_mem(addr, 4);
                    addr +=4;
                    if(!(val & 1)) fault ("INVSTATE");
                    next = val & ~1u;

                    // this is for the taken branch penalty, if m0plus then penalty is 1 because it is 2 stage pipline only
                    branch_taken = true;
                    step_mem_accesses++;
                }

                r[13] = addr;
        }


        else if((hw & 0xF800) == 0xC000)// STMIA <Rn>!, {<registers>}
        {
            int rn = (hw >> 8) & 7;
            uint32_t regs = hw & 0xFFu;
            if(regs == 0) fault ("UNDEFINED");

            uint32_t addr = r[rn];

            for(int i =0; i < 8; i++)
            {
                if(regs & (1 << i))
                {
                    write_mem(addr, r[i], 4);
                    addr = addr +4;

                    step_mem_accesses++;
                }
            }

            r[rn] = addr;
        }

        else if((hw & 0xF800) == 0xC800)  // LDMIA <Rn>!, {<registers>}
        {
            int rn = (hw >> 8) & 7;
            uint32_t regs = hw & 0xFFu;
            if(regs == 0) fault("UNDEFINED");

            uint32_t addr = r[rn];

            for(int i =0; i < 8; i++)
            {
                if(regs & (1 << i))
                {
                    r[i] = read_mem(addr,4);
                    addr = addr +4;

                    step_mem_accesses++;
                }
            }

            if(!(regs & (1 << rn)))
            {
                r[rn] = addr;


            }
        }


    
    else {
        fault("UNDEFINED");
    }

    r[15] = next;

    if (trace_enabled && trace_fp)
        write_trace(pc, hw, hw2, is_32bit, old_regs);
    instret++;
    // Charge only retired instructions. Fetches are outside step_mem_accesses.
    cycles += 1 + step_mem_accesses;
    if (branch_taken) {
        cycles += std::strcmp(cpu, "m0plus") == 0 ? 1 : 2;
        if (is_32bit) ++cycles; // BL is the only supported 32-bit branch.
    }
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
}
 // namespace

int main(int argc, char **argv)
{
  

    parse_options(argc, argv);

    load_dump(program);
    
    if (dis_asm) {
        disasm(); 
        return 0; 
             }         

    if (trace_file) {
        trace_fp = std::fopen(trace_file, "wb");
        if (!trace_fp) {
            std::perror(trace_file);
            return 2;
        }
         
        trace_enabled = true;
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
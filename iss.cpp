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
                      uint32_t &next)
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
            break;
        case 1: //CMP                                              
            add_with_carry(read_operand(rd), ~source, 1);
            break;
        case 2:// MOV                                              
            write_alu_result(rd, source, next);
            break;
        case 3:// BX or BLX                                             
            if (hw & 7u) fault("UNDEFINED");
            if ((source & 1u) == 0) fault("INVSTATE");
             // BLX
            if (hw & 0x0080u) r[14] = (pc + 2u) | 1u;                     

            next = source & ~1u;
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

    // Conditional B. Condition E is undefined. Condition F is SVC.
    if ((hw & 0xF000u) == 0xD000u) {
        const unsigned cond = (hw >> 8) & 15u;
        if (cond == 0xEu) fault("UNDEFINED");
        if (cond == 0xFu) return false;
        if (condition_passed(cond)) next = pc + 4u + signed_field(hw & 0xFFu, 8) * 2;
        return true;
    }
    //unconditional B uses a signed 11-bit halfword
    if ((hw & 0xF800u) == 0xE000u) {
        next = pc + 4u + signed_field(hw & 0x7FFu, 11) * 2;
        return true;
    }
    return false;
}

void svc(int n) {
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


//kind of modularity: i combined everything related to member B work(arithemtic and branches if this check point) into a function that is only called by the step()

/* Execute one instruction. r[15] holds the address of the current
   instruction; an instruction that reads pc must see r[15] + 4. */
void step() {
    const uint32_t pc = r[15];            // Address of this instruction
    const uint32_t hw = read_mem(pc, 2);  // Read the first 16 bits
    uint32_t next = pc + 2u;             // Default for a 16-bit instruction

    if ((hw >> 11) >= 0x1Du) {
        const uint32_t hw2 = read_mem(pc + 2u, 2);
        next = pc + 4u;

        if (!execute_member_b(hw, hw2, pc, next)) {
            fault("UNDEFINED");
        }
    }
    else if ((hw & 0xFF00u) == 0xDF00u) {
        // SVC uses the lowest 8 bits as the service number.
        svc(hw & 0xFFu);
    }
    else if (!execute_member_b(hw, 0, pc, next)) {
        // In the merged version, try the team's other handlers here.
        fault("UNDEFINED");
    }

    r[15] = next;  // Move to the next instruction
    ++instret;  
}

} // namespace

int main(int argc, char **argv) {
    /* TODO: parse the options in section 6 */
    if (argc != 2) { std::fprintf(stderr, "usage: %s PROGRAM\n", argv[0]); return 2; }
    load_dump(argv[1]);
    reset();
    for (;;){
        if (instret >= MAX_INSTR) {
            std::fprintf(stderr, "LIMIT at pc=0x%08x\n", r[15]);
            std::exit(254);
        }
        step();
    }
}
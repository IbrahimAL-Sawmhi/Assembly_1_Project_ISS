/* iss.cpp -- CSCE 2303 Cortex-M0 simulator skeleton (C++ port).
   Build: g++ -std=c++17 -O2 -Wall -o iss iss.cpp      Run: ./iss prog.dump */
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <array>
#include <string>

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
}

/* Load a `readelf -x` dump. A data line looks like
     "  0x00000100 094811df 0a2000f0 03f812df 002000df .H... ......"
   The 35 characters after the address hold up to 16 bytes; the rest is ASCII. */
void load_dump(const char *path)
{
    std::FILE *f = std::fopen(path, "r");
    if (!f) { std::perror(path); std::exit(253); }
    char line[256];

    bool inside_text = false; //
    bool started = false;

    while (std::fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ') s++;

        std::string text_line(s); //
        if(text_line.find("Hex dump of section") == 0)
        {
            inside_text = (text_line.find("'.text'") != std::string::npos);
            continue;
        }

        if (std::strncmp(s, "0x", 2) != 0) continue;     /* headers, blank lines */
        uint32_t addr = static_cast<uint32_t>(std::strtoul(s, &s, 16));

        if(inside_text && !started) //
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
        if(inside_text)
            {
                text_end = addr; //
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

//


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
    "eq", "ne", "cs", "cc", "mi", "pl","vs","vc", "hi", "ls", "ge", "le", "gt" ,"le"
};
//
void disasm()
{
    uint32_t pc = text_start;

    while(pc < text_end)
    {
        uint16_t hw = read_mem(pc, 2);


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
            std::printf("%08x: %04x     \tsub\tsp, sp, #%d\n",  pc, hw, imm7);
        }


       else if((hw & 0xF800) == 0x0000) // LSLS <Rd>, <Rm>, #<imm5>
       {
        int imm5 = (hw >> 6) & 0x1F;
        int rm = (hw >> 3) & 0x7;
        int rd = hw &0x7;
        std::printf("%08x: %04x     \tlsls\t%s, %s, #%d\n",pc, hw, reg_name(rd), reg_name(rm), imm5);
       }

       else if ((hw & 0xF800) == 0x0800) // LSLS <Rd>, <Rm>, #<imm5>
       {
        int imm5 = (hw >> 6) & 0x1F; 
        int rm =  (hw >> 3) & 0x7;
        int rd = hw & 0x7;
        if(imm5 ==0)
        {
                std::printf("%08x: %04x     \tmov\t%s, %s\n",pc, hw, reg_name(rd), reg_name(rm));
        }
        else
        {
            std::printf("%08x: %04x     \tlsrs\t%s, %s, #%d\n",pc, hw, reg_name(rd), reg_name(rm), imm5);
        }
        
       }

       else if ((hw & 0xFFC0) == 0x4100) // ASRS <Rdn>, <Rm>
       {
        int rm = (hw >> 3) & 0x7;
        int rdn = hw & 0x7;
        std::printf("%08x: %04x     \tasrs\t%s, %s\n",  pc, hw, reg_name(rdn), reg_name(rm));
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
            std::printf("%08x: %04x     \trsbs\t%s, %s\n",pc, hw, reg_name(rd), reg_name(rn));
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
             std::printf("%08x: %04x     \tmov\t%s, %s\n", pc, hw, reg_name(rd), reg_name(rm));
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
void step()
{
    uint32_t pc = r[15];
    uint32_t hw = read_mem(pc, 2);
    uint32_t next = pc + 2;

    ;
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

 // namespace
}

int main(int argc, char **argv)
{
    /* TODO: parse the options in section 6 */
    if (argc != 2) { std::fprintf(stderr, "usage: %s PROGRAM\n", argv[0]); return 2; }
    load_dump(argv[1]);

    disasm();
    reset();
    for (;;) {
        if (instret >= MAX_INSTR) {
            std::fprintf(stderr, "LIMIT at pc=0x%08x\n", r[15]);
            std::exit(254);
        }
        step();
    }

    

}

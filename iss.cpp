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

        std::string text_line(s); // this will create a c++ string from current line using the pointer s
        if(text_line.find("Hex dump of section") == 0) // 0 means it is found
        {
            inside_text = (text_line.find("'.text'") != std::string::npos);
            continue; // we continure because we do not want to process section headers
        }

        if (std::strncmp(s, "0x", 2) != 0) continue;     /* headers, blank lines */
        uint32_t addr = static_cast<uint32_t>(std::strtoul(s, &s, 16)); // 16 means interpret the number using base 16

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
            *p = static_cast<uint8_t>(byte); // writing the bytes

            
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


    else if((hw & 0xF800) == 0x6800) // LDR <Rt>, [<Rn>, #<imm5>] 
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F) << 2;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            r[rt] = read_mem(r[rn] + imm5, 4);
        }


    
        else if ((hw & 0xFE00) == 0x5800) // LDR <Rt>, [<Rn>, <Rm>]
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >>3) & 0x7;
            int rt = hw & 0x7;;
            r[rt] = read_mem(r[rn] +r[rm], 4);
        }


        
        else if((hw & 0xF800) == 0x9800)  // LDR <Rt>, [SP, #<imm8>]
        {
            int rt = (hw >> 8) & 0x7;
            uint32_t imm8 = (hw & 0xFF) << 2; // to match the r[13] which is also uint32
            r[rt] = read_mem(r[13] +imm8, 4);
        }


         
        else if ((hw & 0xF800) == 0x4800) // LDR <Rt>, [PC, #<imm8>]
        {
            int rt   = (hw >> 8) & 0x7;
            uint32_t imm8 = (hw & 0xFF) << 2;
            uint32_t base = ((pc+4) /4) *4;  //this is to align the address
            r[rt] = read_mem(base+imm8, 4); // it does not read an instruction
           
        }
        
        else if ((hw & 0xFE00) == 0x5C00) // LDRB <Rt>, [<Rn>, <Rm>] 
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            r[rt] = read_mem(r[rn] + r[rm], 1);
        }

        
        else if ((hw & 0xF800) == 0x7800) // LDRB <Rt>, [<Rn>, #<imm5>]
        {
            int imm5 = (hw  >> 6) & 0x1F;
            int rn = (hw  >> 3) & 7;
            int rt = hw & 7;
            r[rt] = read_mem(r[rn] + imm5,1);
        }

        
        else if ((hw & 0xFE00) == 0x5A00) // LDRH <Rt>, [<Rn>, <Rm>] 
        {
            int rm = (hw >> 6) & 0x7;
            int rn = (hw >> 3) & 0x7;
            int rt = hw & 0x7;
            r[rt] = read_mem(r[rn] + r[rm], 2);
        }


        
        else if((hw & 0xF800) == 0x8800)  // LDRH <Rt>, [<Rn>, #<imm5>]
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F ) << 1;
            int rn   = (hw >> 3) & 0x7;
            int rt   = hw & 0x7;
            r[rt] = read_mem(r[rn] +imm5,2);
          
        }

        else if((hw & 0xFE00) == 0x5600) // LDRSB Rt, [Rn, Rm] 
        {
            int rm = (hw >> 6) & 7;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            r[rt] = (int8_t) read_mem(r[rn] + r[rm], 1); // becaseu we want an 1 signed byte, and read_mem return uint32
        }

        else if ((hw & 0xFE00) == 0x5E00)
        {
            int rm = (hw >> 6) & 7;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            r[rt] = (int16_t) read_mem(r[rn] + r[rm], 2);
        }

        else if ((hw & 0xF800) == 0x6000) // STR Rt, [Rn, #imm5]
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F) << 2;
            int rn = (hw >> 3) & 7;
            int rt = hw &7;
            write_mem(r[rn]+imm5, r[rt],4);
        }

        else if((hw & 0xF800) == 0x9000) //STR Rt, [SP, #imm8]
        {
            int rt = (hw >> 8) &7;
            uint32_t imm8 = (hw & 0xFF) << 2;
            write_mem(r[13] + imm8, r[rt], 4);
        }


        else if ((hw & 0xFE00) == 0x5000) // STR Rt, [Rn, Rm]
        {
            int rm = (hw >> 6) &7;
            int rn = (hw >> 3) & 7;
            int rt = hw &7;
            write_mem(r[rn] + r[rm], r[rt], 4);
        }

        else if((hw & 0xF800) == 0x8000) // STRH Rt, [Rn, #imm5]
        {
            uint32_t imm5 = ((hw >> 6) & 0x1F) << 1;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            write_mem(r[rn] + imm5, r[rt] & 0xFFFFu, 2);
        }
        

        else if ((hw & 0xFE00) == 0x5200) // STRH Rt, [Rn, Rm]
        {
            int rm = (hw >>6) & 7;
            int rn = (hw >> 3) & 7;
            int rt =hw & 7;
            write_mem(r[rn]+ r[rm], r[rt] & 0xFFFFu, 2); 
        }

        else if ((hw & 0xF800) == 0x7000) // STRB Rt, [Rn, #imm5]
        {
            uint32_t imm5 = (hw >> 6) & 0x1F;
            int rn = (hw >> 3) & 7;
            int rt = hw & 7;
            write_mem(r[rn] + imm5, r[rt] & 0xFFu, 1);
        }

        else if ((hw & 0xFE00) == 0x5400)  // STRB Rt, [Rn, Rm]
        {
            int rm = (hw >> 6) & 7;
            int rn = (hw >> 3) & 7;
            int rt = hw &7;
            write_mem(r[rn] + r[rm], r[rt] & 0xFFu, 1);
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
            }

            for(int i =7; i >=0; i--)
            {
                if(regs & (1 << i)) // is the register selected ?
                {
                    addr = addr -4;
                    write_mem(addr, r[i], 4); 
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
                    }
                }

                if(regs & (1 << 8))
                {
                    uint32_t val = read_mem(addr, 4);
                    addr +=4;
                    if(!(val & 1)) fault ("INVSTATE");
                    next = val & ~1u;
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
    instret++;
    /* TODO: write a trace line here when --trace is given (section 6) */
}

 // namespace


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

// iss.cpp -- CSCE 2303 Cortex-M0 simulator skeleton.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -o iss iss.cpp
// Run:   ./iss prog.dump

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

constexpr std::uint32_t ROM_BASE = 0x00000000u;
constexpr std::uint32_t ROM_SIZE = 1u << 20;   // 1 MB
constexpr std::uint32_t RAM_BASE = 0x20000000u;
constexpr std::uint32_t RAM_SIZE = 256u << 10; // 256 KB
constexpr std::uint64_t MAX_INSTR = 100000000ull;

std::uint8_t rom[ROM_SIZE]{};
std::uint8_t ram[RAM_SIZE]{};
std::uint32_t r[16]{}; // r[13] = SP, r[14] = LR, r[15] = PC
int N = 0, Z = 0, C = 0, V = 0; // APSR flags
std::uint64_t instret = 0;

[[noreturn]] void fault(const char* kind)
{
    std::fprintf(stderr, "FAULT %s at pc=0x%08x\n", kind, r[15]);
    std::exit(255);
}

// Return a pointer to the byte at addr, or nullptr for an unmapped address.
std::uint8_t* mem_ptr(std::uint32_t addr)
{
    if (addr - ROM_BASE < ROM_SIZE) return &rom[addr - ROM_BASE];
    if (addr - RAM_BASE < RAM_SIZE) return &ram[addr - RAM_BASE];
    return nullptr;
}

std::uint32_t read_mem(std::uint32_t addr, int size) // 1, 2, or 4 bytes
{
    if (addr % size) fault("UNALIGNED");
    const std::uint8_t* bytes = mem_ptr(addr);
    if (!bytes) fault("BUS");

    // In little-endian memory, the lowest address holds the least significant byte.
    std::uint32_t value = 0;
    for (int i = size - 1; i >= 0; --i) {
        value = (value << 8) | bytes[i];
    }
    return value;
}

void write_mem(std::uint32_t addr, std::uint32_t value, int size)
{
    if (addr % size) fault("UNALIGNED");
    if (addr - RAM_BASE >= RAM_SIZE) fault("BUS"); // Only RAM is writable.

    for (int i = 0; i < size; ++i) {
        ram[addr - RAM_BASE + i] = static_cast<std::uint8_t>(value >> (8 * i));
    }
}

// Load a readelf -x dump. The 35 characters after the address and its
// separating space hold up to 16 bytes. The ASCII column follows.
void load_dump(const char* path)
{
    std::FILE* file = std::fopen(path, "r");
    if (!file) {
        std::perror(path);
        std::exit(253);
    }

    char line[256];
    while (std::fgets(line, sizeof line, file)) {
        char* cursor = line;
        while (*cursor == ' ') ++cursor;
        if (std::strncmp(cursor, "0x", 2) != 0) continue;

        auto addr = static_cast<std::uint32_t>(std::strtoul(cursor, &cursor, 16));
        ++cursor; // Skip the space after the address.

        for (int i = 0; i + 1 < 35 && cursor[i] && cursor[i] != '\n';) {
            if (cursor[i] == ' ') {
                ++i;
                continue;
            }

            unsigned byte;
            if (std::sscanf(cursor + i, "%2x", &byte) != 1) break;

            std::uint8_t* destination = mem_ptr(addr++);
            if (!destination) {
                std::fprintf(stderr, "load error\n");
                std::exit(253);
            }

            *destination = static_cast<std::uint8_t>(byte);
            i += 2;
        }
    }
}
/*
    AuxFormats.h - A/UX COFF and m68k ELF32 definitions shared by the host tools.

    Both formats are big-endian; every multi-byte field is read and written
    through the helpers below so the tools work on any host.
*/
#pragma once

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace aux
{

using Bytes = std::vector<uint8_t>;

[[noreturn]] inline void fail(const std::string& msg)
{
    throw std::runtime_error(msg);
}

inline uint16_t get16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
inline uint32_t get32(const uint8_t* p)
{
    return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
inline void put16(uint8_t* p, uint16_t v) { p[0] = v >> 8; p[1] = uint8_t(v); }
inline void put32(uint8_t* p, uint32_t v)
{
    p[0] = v >> 24; p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v);
}

/* Bounds-checked big-endian reads from a byte buffer. */
class Reader
{
public:
    Reader(const uint8_t* data, size_t size) : data_(data), size_(size) {}
    explicit Reader(const Bytes& b) : data_(b.data()), size_(b.size()) {}

    size_t size() const { return size_; }
    const uint8_t* at(size_t off, size_t n) const
    {
        if (off > size_ || n > size_ - off)
            fail("truncated file (read of " + std::to_string(n) + " bytes at " +
                 std::to_string(off) + ")");
        return data_ + off;
    }
    uint8_t u8(size_t off) const { return *at(off, 1); }
    uint16_t u16(size_t off) const { return get16(at(off, 2)); }
    uint32_t u32(size_t off) const { return get32(at(off, 4)); }
    int16_t s16(size_t off) const { return int16_t(u16(off)); }
    int32_t s32(size_t off) const { return int32_t(u32(off)); }

private:
    const uint8_t* data_;
    size_t size_;
};

/* Appends big-endian values to a growing buffer. */
class Writer
{
public:
    Bytes buf;

    size_t pos() const { return buf.size(); }
    void u8(uint8_t v) { buf.push_back(v); }
    void u16(uint16_t v) { buf.push_back(v >> 8); buf.push_back(uint8_t(v)); }
    void u32(uint32_t v)
    {
        u16(uint16_t(v >> 16));
        u16(uint16_t(v));
    }
    void bytes(const void* p, size_t n)
    {
        auto b = static_cast<const uint8_t*>(p);
        buf.insert(buf.end(), b, b + n);
    }
    void bytes(const Bytes& b) { buf.insert(buf.end(), b.begin(), b.end()); }
    void zeros(size_t n) { buf.insert(buf.end(), n, 0); }
    void align(size_t a)
    {
        while (buf.size() % a)
            buf.push_back(0);
    }
    void patch32(size_t off, uint32_t v) { put32(buf.data() + off, v); }
};

Bytes readFile(const std::string& path);
void writeFile(const std::string& path, const Bytes& data, bool executable = false);

namespace coff
{
    /* File header (filehdr.h) */
    inline constexpr uint16_t MC68MAGIC = 0520;
    inline constexpr size_t FILHSZ = 20;
    inline constexpr uint16_t F_RELFLG = 0x0001;
    inline constexpr uint16_t F_EXEC = 0x0002;
    inline constexpr uint16_t F_LNNO = 0x0004;
    inline constexpr uint16_t F_LSYMS = 0x0008;
    inline constexpr uint16_t F_AR32W = 0x0200;

    /* Optional header (aouthdr.h) */
    inline constexpr uint16_t ZMAGIC = 0413;
    inline constexpr size_t AOUTSZ = 28;

    /* Section header (scnhdr.h) */
    inline constexpr size_t SCNHSZ = 40;
    inline constexpr uint32_t STYP_TEXT = 0x0020;
    inline constexpr uint32_t STYP_DATA = 0x0040;
    inline constexpr uint32_t STYP_BSS = 0x0080;
    inline constexpr uint32_t STYP_INFO = 0x0200;
    inline constexpr uint32_t STYP_LIB = 0x0800;

    /* Relocation entries (reloc.h) */
    inline constexpr size_t RELSZ = 10;
    enum class Reloc : uint16_t
    {
        RELBYTE = 0x0f,
        RELWORD = 0x10,
        RELLONG = 0x11,
        PCRBYTE = 0x12,
        PCRWORD = 0x13,
        PCRLONG = 0x14,
    };

    /* Symbol table (syms.h, storclass.h) */
    inline constexpr size_t SYMESZ = 18;
    inline constexpr int16_t N_DEBUG = -2;
    inline constexpr int16_t N_ABS = -1;
    inline constexpr int16_t N_UNDEF = 0;
    inline constexpr uint8_t C_NULL = 0;
    inline constexpr uint8_t C_EXT = 2;
    inline constexpr uint8_t C_STAT = 3;
    inline constexpr uint8_t C_LABEL = 6;
    inline constexpr uint8_t C_FCN = 101;
    inline constexpr uint8_t C_FILE = 103;

    /* Page-aligned data base of a demand-paged A/UX executable. */
    inline constexpr uint32_t DATA_SEGMENT_BASE = 0x400000;
}

namespace elf
{
    inline constexpr uint16_t ET_REL = 1;
    inline constexpr uint16_t ET_EXEC = 2;
    inline constexpr uint16_t EM_68K = 4;

    inline constexpr uint32_t SHT_NULL = 0;
    inline constexpr uint32_t SHT_PROGBITS = 1;
    inline constexpr uint32_t SHT_SYMTAB = 2;
    inline constexpr uint32_t SHT_STRTAB = 3;
    inline constexpr uint32_t SHT_RELA = 4;
    inline constexpr uint32_t SHT_NOBITS = 8;
    inline constexpr uint32_t SHT_INIT_ARRAY = 14;
    inline constexpr uint32_t SHT_FINI_ARRAY = 15;
    inline constexpr uint32_t SHT_PREINIT_ARRAY = 16;

    inline constexpr uint32_t SHF_WRITE = 1;
    inline constexpr uint32_t SHF_ALLOC = 2;
    inline constexpr uint32_t SHF_EXECINSTR = 4;
    inline constexpr uint32_t SHF_INFO_LINK = 0x40;

    inline constexpr uint16_t SHN_UNDEF = 0;
    inline constexpr uint16_t SHN_LORESERVE = 0xff00;
    inline constexpr uint16_t SHN_ABS = 0xfff1;
    inline constexpr uint16_t SHN_COMMON = 0xfff2;

    inline constexpr uint8_t STB_LOCAL = 0;
    inline constexpr uint8_t STB_GLOBAL = 1;
    inline constexpr uint8_t STB_WEAK = 2;
    inline constexpr uint8_t STT_NOTYPE = 0;
    inline constexpr uint8_t STT_OBJECT = 1;
    inline constexpr uint8_t STT_FUNC = 2;
    inline constexpr uint8_t STT_SECTION = 3;
    inline constexpr uint8_t STT_FILE = 4;

    inline constexpr uint32_t R_68K_32 = 1;
    inline constexpr uint32_t R_68K_16 = 2;
    inline constexpr uint32_t R_68K_8 = 3;
    inline constexpr uint32_t R_68K_PC32 = 4;
    inline constexpr uint32_t R_68K_PC16 = 5;
    inline constexpr uint32_t R_68K_PC8 = 6;

    inline constexpr size_t EHDR_SIZE = 52;
    inline constexpr size_t SHDR_SIZE = 40;
    inline constexpr size_t SYM_SIZE = 16;
    inline constexpr size_t RELA_SIZE = 12;

    struct Shdr
    {
        uint32_t name, type, flags, addr, offset, size, link, info, addralign, entsize;
    };

    struct Sym
    {
        std::string name;
        uint32_t value = 0, size = 0;
        uint8_t bind = STB_LOCAL, type = STT_NOTYPE;
        uint16_t shndx = SHN_UNDEF;
    };
}

/* "!<arch>\n" archives, SysV/GNU flavour. */
namespace ar
{
    struct Member
    {
        std::string name;
        Bytes data;
    };
    bool isArchive(const Bytes& data);
    std::vector<Member> read(const Bytes& data);
    Bytes write(const std::vector<Member>& members);
}

}

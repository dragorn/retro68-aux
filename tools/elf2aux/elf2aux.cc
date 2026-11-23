/*
    elf2aux - linker front end for A/UX.

    Installed as m68k-apple-aux-ld (and as ld in the tool directory).  It runs
    the real ELF linker (ld.bfd, next to it) with the A/UX linker script and
    converts the result into a demand-paged (0413) A/UX COFF executable.
    Relocatable links (-r) and informational options go straight to ld.bfd.

    Wrapper-only options (removed before ld.bfd sees them):
      --keep-elf      also keep the linked ELF file as OUTPUT.elf
                      (the same happens when AUX_KEEP_ELF is set)
      --elf2aux IN OUT
                      only convert an already linked ELF executable

    A/UX maps the executable file at address 0, so text starts right after
    the headers; data is mapped at 0x400000 plus its file offset.
*/

#include "AuxFormats.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <map>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

extern char** environ;

using namespace aux;

namespace
{

/* Headers of the executable we write: file header, a.out header and the
   .text/.data/.bss section headers.  The linker script places .text here. */
constexpr uint32_t NUM_SECTIONS = 3;
constexpr uint32_t HEADER_SIZE = coff::FILHSZ + coff::AOUTSZ + NUM_SECTIONS * coff::SCNHSZ;
static_assert(HEADER_SIZE == 0xa8, "aux.ld assumes the text section starts at 0xa8");

struct ElfSection
{
    std::string name;
    elf::Shdr hdr;
};

struct ElfImage
{
    Bytes file;
    uint32_t entry;
    std::vector<ElfSection> sections;
    std::vector<elf::Sym> symbols;

    const ElfSection* find(const std::string& name) const
    {
        for (auto& s : sections)
            if (s.name == name)
                return &s;
        return nullptr;
    }
};

ElfImage readElf(const std::string& path)
{
    ElfImage img;
    img.file = readFile(path);
    Reader r(img.file);
    if (r.size() < elf::EHDR_SIZE || std::memcmp(r.at(0, 4), "\x7f" "ELF", 4) != 0)
        fail(path + ": not an ELF file");
    if (r.u8(4) != 1 || r.u8(5) != 2 || r.u16(18) != elf::EM_68K)
        fail(path + ": not a 32-bit big-endian m68k ELF file");
    if (r.u16(16) != elf::ET_EXEC)
        fail(path + ": not an executable");

    img.entry = r.u32(24);
    uint32_t shoff = r.u32(32);
    uint16_t shentsize = r.u16(46), shnum = r.u16(48), shstrndx = r.u16(50);
    if (shentsize != elf::SHDR_SIZE)
        fail(path + ": unexpected section header size");

    std::vector<elf::Shdr> hdrs(shnum);
    for (unsigned i = 0; i < shnum; i++)
    {
        size_t o = shoff + size_t(i) * elf::SHDR_SIZE;
        elf::Shdr& h = hdrs[i];
        h.name = r.u32(o); h.type = r.u32(o + 4); h.flags = r.u32(o + 8);
        h.addr = r.u32(o + 12); h.offset = r.u32(o + 16); h.size = r.u32(o + 20);
        h.link = r.u32(o + 24); h.info = r.u32(o + 28);
        h.addralign = r.u32(o + 32); h.entsize = r.u32(o + 36);
    }
    auto str = [&](uint32_t sec, uint32_t off) {
        size_t p = size_t(hdrs.at(sec).offset) + off;
        std::string s;
        while (char c = char(r.u8(p++)))
            s.push_back(c);
        return s;
    };
    for (unsigned i = 0; i < shnum; i++)
        img.sections.push_back({str(shstrndx, hdrs[i].name), hdrs[i]});

    for (unsigned i = 0; i < shnum; i++)
    {
        if (hdrs[i].type != elf::SHT_SYMTAB)
            continue;
        for (uint32_t off = elf::SYM_SIZE; off + elf::SYM_SIZE <= hdrs[i].size; off += elf::SYM_SIZE)
        {
            size_t o = hdrs[i].offset + off;
            elf::Sym s;
            s.name = str(hdrs[i].link, r.u32(o));
            s.value = r.u32(o + 4);
            s.size = r.u32(o + 8);
            s.bind = r.u8(o + 12) >> 4;
            s.type = r.u8(o + 12) & 0xf;
            s.shndx = r.u16(o + 14);
            img.symbols.push_back(s);
        }
    }
    return img;
}

Bytes sectionData(const ElfImage& img, const ElfSection* s)
{
    if (!s || s->hdr.type == elf::SHT_NOBITS || s->hdr.size == 0)
        return {};
    Reader r(img.file);
    const uint8_t* p = r.at(s->hdr.offset, s->hdr.size);
    return Bytes(p, p + s->hdr.size);
}

void convert(const std::string& in, const std::string& out)
{
    ElfImage img = readElf(in);

    const ElfSection* text = img.find(".text");
    const ElfSection* data = img.find(".data");
    const ElfSection* bss = img.find(".bss");
    if (!text)
        fail(in + ": no .text section");

    for (auto& s : img.sections)
        if ((s.hdr.flags & elf::SHF_ALLOC) && s.hdr.size &&
            s.name != ".text" && s.name != ".data" && s.name != ".bss")
            fail(in + ": section " + s.name + " is outside .text/.data/.bss; "
                 "link with the A/UX linker script");

    if (text->hdr.addr != HEADER_SIZE)
        fail(in + ": .text must start at 0xa8, not 0x" + [&] {
            char b[16]; std::snprintf(b, sizeof b, "%x", text->hdr.addr); return std::string(b); }());

    Bytes textBytes = sectionData(img, text);
    Bytes dataBytes = sectionData(img, data);
    uint32_t tsize = uint32_t(textBytes.size());
    uint32_t textEnd = HEADER_SIZE + tsize;

    /* .data's address fixes its file offset; an empty .data still gets one */
    uint32_t dataAddr = data ? data->hdr.addr : coff::DATA_SEGMENT_BASE + textEnd;
    if (dataAddr < coff::DATA_SEGMENT_BASE + textEnd)
        fail(in + ": .data overlaps the text pages");
    uint32_t dataOff = dataAddr - coff::DATA_SEGMENT_BASE;

    /* bss must directly follow data; fill any alignment gap with zeros */
    uint32_t bssAddr = bss ? bss->hdr.addr : dataAddr + uint32_t(dataBytes.size());
    uint32_t bssSize = bss ? bss->hdr.size : 0;
    if (bssAddr < dataAddr + dataBytes.size())
        fail(in + ": .bss overlaps .data");
    dataBytes.resize(bssAddr - dataAddr, 0);
    uint32_t dsize = uint32_t(dataBytes.size());

    /* Symbols: everything that names an address in the program. */
    auto secNum = [&](uint16_t shndx) -> int16_t {
        if (shndx == elf::SHN_ABS)
            return coff::N_ABS;
        if (shndx == 0 || shndx >= img.sections.size())
            return 0;
        const std::string& n = img.sections[shndx].name;
        return n == ".text" ? 1 : n == ".data" ? 2 : n == ".bss" ? 3 : 0;
    };
    Writer syms;
    std::string strtab;
    uint32_t nsyms = 0;
    for (const auto& s : img.symbols)
    {
        if (s.type == elf::STT_SECTION || s.type == elf::STT_FILE || s.name.empty())
            continue;
        if (s.name.size() > 1 && s.name[0] == '.' && s.name[1] == 'L')
            continue;
        int16_t scn = secNum(s.shndx);
        if (scn == 0)
            continue;
        if (s.name.size() <= 8)
        {
            char n[8] = {};
            std::memcpy(n, s.name.data(), s.name.size());
            syms.bytes(n, 8);
        }
        else
        {
            syms.u32(0);
            syms.u32(uint32_t(4 + strtab.size()));
            strtab += s.name;
            strtab.push_back('\0');
        }
        syms.u32(s.value);
        syms.u16(uint16_t(scn));
        syms.u16(0);
        syms.u8(s.bind == elf::STB_LOCAL ? coff::C_STAT : coff::C_EXT);
        syms.u8(0);
        nsyms++;
    }

    uint32_t symptr = nsyms ? dataOff + dsize : 0;
    uint16_t flags = coff::F_AR32W | coff::F_RELFLG | coff::F_EXEC | coff::F_LNNO;
    if (!nsyms)
        flags |= coff::F_LSYMS;

    Writer w;
    /* file header */
    w.u16(coff::MC68MAGIC);
    w.u16(NUM_SECTIONS);
    w.u32(uint32_t(std::time(nullptr)));
    w.u32(symptr);
    w.u32(nsyms);
    w.u16(coff::AOUTSZ);
    w.u16(flags);
    /* a.out header */
    w.u16(coff::ZMAGIC);
    w.u16(0);
    w.u32(tsize);
    w.u32(dsize);
    w.u32(bssSize);
    w.u32(img.entry);
    w.u32(HEADER_SIZE);
    w.u32(dataAddr);
    /* section headers */
    auto section = [&](const char* name, uint32_t addr, uint32_t size, uint32_t ptr, uint32_t type) {
        char n[8] = {};
        std::memcpy(n, name, std::strlen(name));
        w.bytes(n, 8);
        w.u32(addr); w.u32(addr); w.u32(size); w.u32(ptr);
        w.u32(0); w.u32(0); w.u16(0); w.u16(0);
        w.u32(type);
    };
    section(".text", HEADER_SIZE, tsize, HEADER_SIZE, coff::STYP_TEXT);
    section(".data", dataAddr, dsize, dsize ? dataOff : 0, coff::STYP_DATA);
    section(".bss", bssAddr, bssSize, 0, coff::STYP_BSS);

    if (w.pos() != HEADER_SIZE)
        fail("internal error: header size");
    w.bytes(textBytes);
    w.zeros(dataOff - w.pos());
    w.bytes(dataBytes);
    if (nsyms)
    {
        w.bytes(syms.buf);
        w.u32(uint32_t(4 + strtab.size()));
        w.bytes(strtab.data(), strtab.size());
    }
    writeFile(out, w.buf, true);
}

std::string selfPath(const char* argv0)
{
    char buf[PATH_MAX];
#ifdef __APPLE__
    uint32_t size = sizeof buf;
    if (_NSGetExecutablePath(buf, &size) == 0)
        argv0 = buf;
#else
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n > 0)
    {
        buf[n] = 0;
        argv0 = buf;
    }
#endif
    char real[PATH_MAX];
    if (!realpath(argv0, real))
        fail(std::string("cannot locate myself (") + argv0 + ")");
    return real;
}

std::string dirName(const std::string& p)
{
    size_t s = p.rfind('/');
    return s == std::string::npos ? "." : p.substr(0, s);
}

int run(const std::vector<std::string>& args)
{
    std::vector<char*> argv;
    for (auto& a : args)
        argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid;
    if (posix_spawn(&pid, argv[0], nullptr, nullptr, argv.data(), environ) != 0)
        fail("cannot run " + args[0]);
    int status;
    if (waitpid(pid, &status, 0) < 0)
        fail("waitpid failed");
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

bool fileExists(const std::string& p)
{
    struct stat st;
    return stat(p.c_str(), &st) == 0;
}

}

int main(int argc, char** argv)
{
    try
    {
        std::vector<std::string> args(argv + 1, argv + argc);
        if (args.size() == 3 && args[0] == "--elf2aux")
        {
            convert(args[1], args[2]);
            return 0;
        }

        /* this binary lives in PREFIX/bin; ld.bfd and the script are known
           relative to it */
        std::string bin = dirName(selfPath(argv[0]));
        std::string prefix = dirName(bin);
        std::string ld = bin + "/m68k-apple-aux-ld.bfd";
        std::string script = prefix + "/m68k-apple-aux/lib/aux.ld";
        if (!fileExists(ld))
            fail("cannot find the real linker " + ld);

        bool passthrough = args.empty();
        bool haveScript = false;
        bool keepElf = std::getenv("AUX_KEEP_ELF") != nullptr;
        std::string output = "a.out";
        std::vector<std::string> ldArgs{ld};
        for (size_t i = 0; i < args.size(); i++)
        {
            const std::string& a = args[i];
            if (a == "--keep-elf")
            {
                keepElf = true;
                continue;
            }
            if (a == "-r" || a == "-Ur" || a == "-i" || a == "--relocatable" ||
                a == "-v" || a == "-V" || a == "--version" || a == "--help" ||
                a == "--verbose" || a == "-verbose")
                passthrough = true;
            auto startsWith = [&](const char* p) { return a.rfind(p, 0) == 0; };
            if (a == "--script" || startsWith("--script=") ||
                (startsWith("-T") && !startsWith("-Ttext") && !startsWith("-Tdata") && !startsWith("-Tbss")))
                haveScript = true;
            if ((a == "-o" || a == "--output") && i + 1 < args.size())
            {
                output = args[++i];
                continue;
            }
            if (a.rfind("--output=", 0) == 0)
            {
                output = a.substr(9);
                continue;
            }
            if (a.size() > 2 && a.rfind("-o", 0) == 0)
            {
                output = a.substr(2);
                continue;
            }
            ldArgs.push_back(a);
        }

        if (passthrough)
        {
            std::vector<std::string> all{ld};
            for (auto& a : args)
                if (a != "--keep-elf")
                    all.push_back(a);
            return run(all);
        }

        if (!haveScript)
        {
            ldArgs.push_back("-T");
            ldArgs.push_back(script);
        }
        std::string elfOut = output + ".elf";
        ldArgs.push_back("-o");
        ldArgs.push_back(elfOut);
        int rc = run(ldArgs);
        if (rc != 0)
            return rc;
        try
        {
            convert(elfOut, output);
        }
        catch (...)
        {
            if (!keepElf)
                unlink(elfOut.c_str());
            throw;
        }
        if (!keepElf)
            unlink(elfOut.c_str());
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "elf2aux: %s\n", ex.what());
        return 1;
    }
    return 0;
}

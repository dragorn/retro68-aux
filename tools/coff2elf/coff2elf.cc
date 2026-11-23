/*
    coff2elf - convert A/UX (m68k SVR2 COFF) relocatable objects and archives
    into m68k ELF32 relocatable objects, so the libraries and startup files of
    an A/UX installation can be linked with modern binutils.

    usage: coff2elf INPUT OUTPUT
    INPUT is a COFF object (magic 0520) or an archive of them; an archive is
    written back as an archive (run ranlib on it afterwards).
*/

#include "AuxFormats.h"

#include <cstdio>
#include <climits>
#include <map>

using namespace aux;

namespace
{

struct CoffSection
{
    std::string name;
    uint32_t vaddr, size, scnptr, relptr, flags;
    uint16_t nreloc;
};

struct CoffSymbol
{
    std::string name;
    int32_t value;
    int16_t scnum;
    uint16_t type;
    uint8_t sclass, numaux;
};

struct OutSection
{
    std::string name;
    uint32_t type, flags, align;
    Bytes data;
    uint32_t size;
    int coffIndex;      /* 1-based COFF section number */
    struct Rela { uint32_t offset, sym, type; int32_t addend; };
    std::vector<Rela> relocs;
};

class StringTable
{
public:
    StringTable() { data_.push_back(0); }
    uint32_t add(const std::string& s)
    {
        if (s.empty())
            return 0;
        auto it = index_.find(s);
        if (it != index_.end())
            return it->second;
        uint32_t off = uint32_t(data_.size());
        data_.insert(data_.end(), s.begin(), s.end());
        data_.push_back(0);
        index_[s] = off;
        return off;
    }
    const Bytes& data() const { return data_; }

private:
    Bytes data_;
    std::map<std::string, uint32_t> index_;
};

std::string coffName(const Reader& r, size_t off, size_t strtab)
{
    const uint8_t* p = r.at(off, 8);
    if (get32(p) == 0)
    {
        size_t s = strtab + get32(p + 4);
        std::string name;
        while (r.u8(s))
            name.push_back(char(r.u8(s++)));
        return name;
    }
    return std::string(reinterpret_cast<const char*>(p), strnlen(reinterpret_cast<const char*>(p), 8));
}

Bytes convertObject(const Bytes& in, const std::string& what)
{
    Reader r(in);
    if (r.size() < coff::FILHSZ || r.u16(0) != coff::MC68MAGIC)
        fail(what + ": not an A/UX m68k COFF object");

    uint16_t nscns = r.u16(2);
    uint32_t symptr = r.u32(8);
    uint32_t nsyms = r.u32(12);
    uint16_t opthdr = r.u16(16);
    if (opthdr)
        fail(what + ": is an executable, not a relocatable object");
    size_t strtab = symptr + size_t(nsyms) * coff::SYMESZ;

    std::vector<CoffSection> secs;
    for (unsigned i = 0; i < nscns; i++)
    {
        size_t o = coff::FILHSZ + opthdr + i * coff::SCNHSZ;
        CoffSection s;
        s.name = coffName(r, o, 0);
        s.vaddr = r.u32(o + 12);
        s.size = r.u32(o + 16);
        s.scnptr = r.u32(o + 20);
        s.relptr = r.u32(o + 24);
        s.nreloc = r.u16(o + 32);
        s.flags = r.u32(o + 36);
        secs.push_back(s);
    }

    std::vector<CoffSymbol> syms(nsyms);
    for (uint32_t i = 0; i < nsyms; i++)
    {
        size_t o = symptr + size_t(i) * coff::SYMESZ;
        CoffSymbol& s = syms[i];
        s.name = coffName(r, o, strtab);
        s.value = r.s32(o + 8);
        s.scnum = r.s16(o + 12);
        s.type = r.u16(o + 14);
        s.sclass = r.u8(o + 16);
        s.numaux = r.u8(o + 17);
        for (unsigned a = 0; a < s.numaux && i + 1 < nsyms; a++)
            syms[++i].sclass = 0xff;  /* aux entry, not a symbol */
    }

    /* ELF section 0 is the null section; output sections follow from index 1. */
    std::vector<OutSection> out;
    std::vector<int> secMap(nscns + 1, 0);   /* COFF section number -> ELF index */
    for (unsigned i = 0; i < nscns; i++)
    {
        const CoffSection& s = secs[i];
        OutSection o;
        o.name = s.name;
        o.align = 4;
        o.size = s.size;
        o.coffIndex = int(i + 1);
        if (s.flags & coff::STYP_TEXT)
        {
            o.type = elf::SHT_PROGBITS;
            o.flags = elf::SHF_ALLOC | elf::SHF_EXECINSTR;
        }
        else if (s.flags & coff::STYP_DATA)
        {
            o.type = elf::SHT_PROGBITS;
            o.flags = elf::SHF_ALLOC | elf::SHF_WRITE;
        }
        else if (s.flags & coff::STYP_BSS)
        {
            o.type = elf::SHT_NOBITS;
            o.flags = elf::SHF_ALLOC | elf::SHF_WRITE;
        }
        else if (s.name == ".init")
        {
            /* the SVR3 .init section (flag 0x400): code run by __istart */
            o.type = elf::SHT_PROGBITS;
            o.flags = elf::SHF_ALLOC | elf::SHF_EXECINSTR;
            o.align = 2;
        }
        else if (s.name == ".ident" || s.name == ".comment")
        {
            o.name = ".comment";
            o.type = elf::SHT_PROGBITS;
            o.flags = 0;
            o.align = 1;
        }
        else
            continue;   /* .lib and other info sections */

        if (o.type != elf::SHT_NOBITS && s.size)
        {
            if (!s.scnptr)
                fail(what + ": section " + s.name + " has no data");
            const uint8_t* p = r.at(s.scnptr, s.size);
            o.data.assign(p, p + s.size);
        }
        secMap[i + 1] = int(out.size() + 1);
        out.push_back(std::move(o));
    }

    /* The section numbers in A/UX symbol tables don't always follow the
       header order: crt2.o has headers .text .init .data .bss, but its
       symbols number them .text=1 .data=2 .bss=3 .init=4.  Each section's
       own symbol (static, named like the section, with an aux entry) gives
       the real mapping; numbers without one keep the header order. */
    std::vector<int> symSec(nscns + 1);
    for (unsigned n = 0; n <= nscns; n++)
        symSec[n] = int(n);
    for (uint32_t i = 0; i < nsyms; i++)
    {
        const CoffSymbol& c = syms[i];
        if (c.sclass != coff::C_STAT || !c.numaux || c.scnum <= 0 || c.scnum > int(nscns))
            continue;
        for (unsigned k = 0; k < nscns; k++)
            if (secs[k].name == c.name)
                symSec[c.scnum] = int(k + 1);
    }

    /* Symbols.  ELF wants locals first, so build two lists and fix up the
       relocation symbol indices once the final order is known. */
    std::vector<elf::Sym> locals(1), globals;   /* locals[0] = null symbol */
    constexpr int64_t unmapped = INT64_MIN;
    std::vector<int64_t> symMap(nsyms, unmapped);   /* >=0 local index, <0 ~global index */
    std::vector<uint32_t> sectionSym(out.size() + 1, 0);
    for (size_t i = 0; i < out.size(); i++)
    {
        elf::Sym s;
        s.type = elf::STT_SECTION;
        s.shndx = uint16_t(i + 1);
        sectionSym[i + 1] = uint32_t(locals.size());
        locals.push_back(s);
    }

    for (uint32_t i = 0; i < nsyms; i++)
    {
        const CoffSymbol& c = syms[i];
        if (c.sclass == 0xff)
            continue;
        if (c.scnum == coff::N_DEBUG || c.sclass == coff::C_FILE || c.sclass == coff::C_NULL)
            continue;

        if (c.scnum > 0)
        {
            if (c.scnum > nscns)
                continue;   /* seen on .ident in some merged objects; never relocated against */
            int scn = symSec[c.scnum];
            int elfSec = secMap[scn];
            if (!elfSec)
                continue;   /* symbol in a dropped section */
            const CoffSection& cs = secs[scn - 1];
            bool isSectionSym = c.sclass == coff::C_STAT && c.name == cs.name && c.numaux;
            if (isSectionSym)
            {
                symMap[i] = sectionSym[elfSec];
                continue;
            }
            elf::Sym s;
            s.name = c.name;
            s.value = uint32_t(c.value) - cs.vaddr;
            s.shndx = uint16_t(elfSec);
            s.type = (cs.flags & coff::STYP_TEXT) ? elf::STT_FUNC : elf::STT_OBJECT;
            if (c.sclass == coff::C_EXT)
            {
                s.bind = elf::STB_GLOBAL;
                symMap[i] = ~int64_t(globals.size());
                globals.push_back(s);
            }
            else
            {
                symMap[i] = int64_t(locals.size());
                locals.push_back(s);
            }
        }
        else if (c.sclass == coff::C_EXT)
        {
            elf::Sym s;
            s.name = c.name;
            s.bind = elf::STB_GLOBAL;
            if (c.scnum == coff::N_ABS)
            {
                s.shndx = elf::SHN_ABS;
                s.value = uint32_t(c.value);
            }
            else if (c.value != 0)
            {
                /* common block: COFF keeps the size in the value */
                s.shndx = elf::SHN_COMMON;
                s.type = elf::STT_OBJECT;
                s.size = uint32_t(c.value);
                s.value = s.size >= 4 ? 4 : s.size >= 2 ? 2 : 1;
            }
            symMap[i] = ~int64_t(globals.size());
            globals.push_back(s);
        }
        else if (c.scnum == coff::N_ABS)
        {
            elf::Sym s;
            s.name = c.name;
            s.shndx = elf::SHN_ABS;
            s.value = uint32_t(c.value);
            symMap[i] = int64_t(locals.size());
            locals.push_back(s);
        }
    }

    auto elfSymIndex = [&](uint32_t coffIdx) -> uint32_t {
        if (coffIdx >= nsyms || symMap[coffIdx] == unmapped)
            fail(what + ": relocation against unsupported symbol " + std::to_string(coffIdx));
        int64_t m = symMap[coffIdx];
        return m >= 0 ? uint32_t(m) : uint32_t(locals.size() + ~m);
    };

    /* Relocations.  COFF keeps (symbol value + addend) in the field, minus the
       field's own address for PC-relative ones; ELF RELA wants the bare
       addend and an empty field. */
    for (auto& o : out)
    {
        const CoffSection& cs = secs[o.coffIndex - 1];
        for (unsigned k = 0; k < cs.nreloc; k++)
        {
            size_t ro = cs.relptr + size_t(k) * coff::RELSZ;
            uint32_t vaddr = r.u32(ro);
            uint32_t symIdx = r.u32(ro + 4);
            auto type = coff::Reloc(r.u16(ro + 8));
            uint32_t off = vaddr - cs.vaddr;

            uint32_t elfType;
            unsigned width;
            bool pcrel = false;
            switch (type)
            {
                case coff::Reloc::RELLONG: elfType = elf::R_68K_32; width = 4; break;
                case coff::Reloc::RELWORD: elfType = elf::R_68K_16; width = 2; break;
                case coff::Reloc::RELBYTE: elfType = elf::R_68K_8; width = 1; break;
                case coff::Reloc::PCRLONG: elfType = elf::R_68K_PC32; width = 4; pcrel = true; break;
                case coff::Reloc::PCRWORD: elfType = elf::R_68K_PC16; width = 2; pcrel = true; break;
                case coff::Reloc::PCRBYTE: elfType = elf::R_68K_PC8; width = 1; pcrel = true; break;
                default:
                    fail(what + ": unknown relocation type " + std::to_string(unsigned(type)));
            }
            if (o.type == elf::SHT_NOBITS || off + width > o.data.size())
                fail(what + ": relocation outside section " + o.name);
            if (symIdx >= nsyms)
                fail(what + ": relocation symbol out of range");

            uint8_t* field = o.data.data() + off;
            int32_t stored = width == 4 ? int32_t(get32(field))
                           : width == 2 ? int16_t(get16(field))
                           : int8_t(*field);
            int32_t addend = stored - syms[symIdx].value;
            if (pcrel)
                addend += int32_t(vaddr);
            std::memset(field, 0, width);
            o.relocs.push_back({off, symIdx, elfType, addend});
        }
    }

    /* Assemble the ELF file: header, section contents, symtab, strtab,
       rela sections, shstrtab, then the section header table. */
    StringTable shstr, str;
    Writer w;
    w.zeros(elf::EHDR_SIZE);

    std::vector<elf::Shdr> shdrs(1, elf::Shdr{});
    for (auto& o : out)
    {
        elf::Shdr h{};
        h.name = shstr.add(o.name);
        h.type = o.type;
        h.flags = o.flags;
        h.addralign = o.align;
        h.size = o.type == elf::SHT_NOBITS ? o.size : uint32_t(o.data.size());
        w.align(o.align);
        h.offset = uint32_t(w.pos());
        w.bytes(o.data);
        shdrs.push_back(h);
    }

    std::vector<elf::Sym> all = locals;
    all.insert(all.end(), globals.begin(), globals.end());
    w.align(4);
    elf::Shdr symtab{};
    symtab.name = shstr.add(".symtab");
    symtab.type = elf::SHT_SYMTAB;
    symtab.offset = uint32_t(w.pos());
    symtab.addralign = 4;
    symtab.entsize = elf::SYM_SIZE;
    symtab.info = uint32_t(locals.size());
    for (const auto& s : all)
    {
        w.u32(str.add(s.name));
        w.u32(s.value);
        w.u32(s.size);
        w.u8(uint8_t(s.bind << 4 | s.type));
        w.u8(0);
        w.u16(s.shndx);
    }
    symtab.size = uint32_t(w.pos() - symtab.offset);
    uint32_t symtabIndex = uint32_t(shdrs.size());
    shdrs.push_back(symtab);

    elf::Shdr strtabH{};
    strtabH.name = shstr.add(".strtab");
    strtabH.type = elf::SHT_STRTAB;
    strtabH.offset = uint32_t(w.pos());
    strtabH.addralign = 1;
    w.bytes(str.data());
    strtabH.size = uint32_t(str.data().size());
    shdrs[symtabIndex].link = uint32_t(shdrs.size());
    shdrs.push_back(strtabH);

    for (size_t i = 0; i < out.size(); i++)
    {
        if (out[i].relocs.empty())
            continue;
        w.align(4);
        elf::Shdr h{};
        h.name = shstr.add(".rela" + out[i].name);
        h.type = elf::SHT_RELA;
        h.flags = elf::SHF_INFO_LINK;
        h.offset = uint32_t(w.pos());
        h.link = symtabIndex;
        h.info = uint32_t(i + 1);
        h.addralign = 4;
        h.entsize = elf::RELA_SIZE;
        for (const auto& rel : out[i].relocs)
        {
            w.u32(rel.offset);
            w.u32(elfSymIndex(rel.sym) << 8 | rel.type);
            w.u32(uint32_t(rel.addend));
        }
        h.size = uint32_t(w.pos() - h.offset);
        shdrs.push_back(h);
    }

    elf::Shdr shstrH{};
    shstrH.name = shstr.add(".shstrtab");
    shstrH.type = elf::SHT_STRTAB;
    shstrH.offset = uint32_t(w.pos());
    shstrH.addralign = 1;
    w.bytes(shstr.data());
    shstrH.size = uint32_t(shstr.data().size());
    uint32_t shstrIndex = uint32_t(shdrs.size());
    shdrs.push_back(shstrH);

    w.align(4);
    uint32_t shoff = uint32_t(w.pos());
    for (const auto& h : shdrs)
    {
        w.u32(h.name); w.u32(h.type); w.u32(h.flags); w.u32(h.addr); w.u32(h.offset);
        w.u32(h.size); w.u32(h.link); w.u32(h.info); w.u32(h.addralign); w.u32(h.entsize);
    }

    uint8_t* e = w.buf.data();
    static constexpr uint8_t ident[16] = {0x7f, 'E', 'L', 'F', 1 /*32*/, 2 /*MSB*/, 1};
    std::memcpy(e, ident, 16);
    put16(e + 16, elf::ET_REL);
    put16(e + 18, elf::EM_68K);
    put32(e + 20, 1);
    put32(e + 32, shoff);
    put16(e + 40, uint16_t(elf::EHDR_SIZE));
    put16(e + 46, uint16_t(elf::SHDR_SIZE));
    put16(e + 48, uint16_t(shdrs.size()));
    put16(e + 50, uint16_t(shstrIndex));
    return std::move(w.buf);
}

}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::fprintf(stderr, "usage: %s INPUT OUTPUT\n", argv[0]);
        return 2;
    }
    try
    {
        Bytes in = readFile(argv[1]);
        if (ar::isArchive(in))
        {
            std::vector<ar::Member> members;
            for (auto& m : ar::read(in))
            {
                if (m.data.size() < 2 || get16(m.data.data()) != coff::MC68MAGIC)
                {
                    std::fprintf(stderr, "%s: skipping non-COFF member %s\n", argv[1], m.name.c_str());
                    continue;
                }
                members.push_back({m.name, convertObject(m.data, std::string(argv[1]) + "(" + m.name + ")")});
            }
            writeFile(argv[2], ar::write(members));
        }
        else
            writeFile(argv[2], convertObject(in, argv[1]));
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "coff2elf: %s\n", ex.what());
        return 1;
    }
    return 0;
}

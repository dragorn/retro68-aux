/*
    auxfs - access to the 4.2BSD FFS filesystems A/UX uses, either a bare
    partition image or a whole disk with an Apple Partition Map.

    usage: auxfs [--part N] IMAGE ls PATH
           auxfs [--part N] IMAGE get PATH DEST
           auxfs [--part N] IMAGE put PATH SRC

    "get" copies a file, or a directory tree, to DEST; symbolic links are
    recreated as links.  "put" overwrites the contents of an existing regular
    file in place with SRC, which must have exactly the same size (no blocks
    are allocated).  Without --part, the first Apple_UNIX_SVR2 partition
    holding an FFS filesystem with a /usr directory is used.
*/

#include "AuxFormats.h"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

using namespace aux;

namespace
{

constexpr uint32_t FS_MAGIC = 0x011954;
constexpr uint32_t SBLOCK_OFFSET = 8192;
constexpr unsigned DINODE_SIZE = 128;
constexpr uint32_t ROOT_INO = 2;

constexpr uint16_t IFMT = 0170000;
constexpr uint16_t IFDIR = 0040000;
constexpr uint16_t IFREG = 0100000;
constexpr uint16_t IFLNK = 0120000;

struct Inode
{
    uint16_t mode;
    uint32_t size;
    int32_t mtime;
    uint32_t db[12];
    uint32_t ib[3];
};

class FFS
{
public:
    FFS(const std::string& path, std::optional<unsigned> part, bool writable = false)
        : in_(path, writable ? std::ios::binary | std::ios::in | std::ios::out
                             : std::ios::binary | std::ios::in)
    {
        if (!in_)
            fail("cannot open " + path);
        base_ = findPartition(part);
        if (!load(base_))
            fail(path + ": no FFS filesystem found");
    }

    Inode inode(uint32_t ino)
    {
        uint32_t cg = ino / ipg_;
        uint64_t cgbase = uint64_t(fpg_) * cg + uint64_t(cgoffset_) * (cg & ~cgmask_);
        uint64_t frag = cgbase + iblkno_ + ((ino % ipg_) / (bsize_ / DINODE_SIZE)) * frag_;
        Bytes blk = readFrag(frag, bsize_);
        Reader r(blk);
        size_t o = (ino % (bsize_ / DINODE_SIZE)) * DINODE_SIZE;
        Inode i;
        i.mode = r.u16(o);
        i.size = r.u32(o + 12);   /* 64-bit size; A/UX only uses the low half */
        i.mtime = r.s32(o + 24);
        for (int k = 0; k < 12; k++)
            i.db[k] = r.u32(o + 40 + 4 * k);
        for (int k = 0; k < 3; k++)
            i.ib[k] = r.u32(o + 88 + 4 * k);
        return i;
    }

    Bytes data(const Inode& i)
    {
        Bytes out;
        out.reserve(i.size);
        forEachBlock(i, [&](uint32_t frag, size_t n) {
            if (frag)
            {
                Bytes b = readFrag(frag, n);
                out.insert(out.end(), b.begin(), b.end());
            }
            else
                out.insert(out.end(), n, 0);
        });
        return out;
    }

    void overwrite(const Inode& i, const Bytes& content)
    {
        if (content.size() != i.size)
            fail("size differs: the file has " + std::to_string(i.size) + " bytes, the new data " +
                 std::to_string(content.size()));
        size_t pos = 0;
        forEachBlock(i, [&](uint32_t frag, size_t n) {
            if (!frag)
                fail("the file has holes");
            in_.clear();
            in_.seekp(std::streamoff(base_ + uint64_t(frag) * fsize_));
            in_.write(reinterpret_cast<const char*>(content.data() + pos), std::streamsize(n));
            if (!in_)
                fail("write failed");
            pos += n;
        });
        in_.flush();
    }

    std::vector<std::pair<std::string, uint32_t>> listdir(const Inode& dir)
    {
        Bytes d = data(dir);
        Reader r(d);
        std::vector<std::pair<std::string, uint32_t>> out;
        size_t p = 0;
        while (p + 8 <= d.size())
        {
            uint32_t ino = r.u32(p);
            uint16_t reclen = r.u16(p + 4);
            uint16_t namlen = r.u16(p + 6);
            if (reclen == 0)
            {
                p = (p / 512 + 1) * 512;
                continue;
            }
            if (ino && p + 8 + namlen <= d.size())
                out.emplace_back(std::string(reinterpret_cast<const char*>(r.at(p + 8, namlen)), namlen), ino);
            p += reclen;
        }
        return out;
    }

    std::optional<uint32_t> lookup(const std::string& path)
    {
        uint32_t ino = ROOT_INO;
        size_t pos = 0;
        while (pos < path.size())
        {
            size_t end = path.find('/', pos);
            if (end == std::string::npos)
                end = path.size();
            std::string part = path.substr(pos, end - pos);
            pos = end + 1;
            if (part.empty())
                continue;
            Inode i = inode(ino);
            if ((i.mode & IFMT) != IFDIR)
                return std::nullopt;
            bool found = false;
            for (auto& [name, child] : listdir(i))
                if (name == part)
                {
                    ino = child;
                    found = true;
                    break;
                }
            if (!found)
                return std::nullopt;
        }
        return ino;
    }

private:
    std::fstream in_;
    uint64_t base_ = 0;
    uint32_t iblkno_, cgoffset_, cgmask_, bsize_, fsize_, frag_, ipg_, fpg_;

    Bytes readAt(uint64_t off, size_t n)
    {
        Bytes b(n);
        in_.clear();
        in_.seekg(std::streamoff(off));
        in_.read(reinterpret_cast<char*>(b.data()), std::streamsize(n));
        b.resize(size_t(in_.gcount()));
        return b;
    }

    /* calls f(fragment, length) for each block of the file in order; 0 = hole */
    void forEachBlock(const Inode& i, const std::function<void(uint32_t, size_t)>& f)
    {
        size_t done = 0;
        auto add = [&](uint32_t frag) {
            if (done >= i.size)
                return false;
            size_t n = std::min<size_t>(bsize_, i.size - done);
            f(frag, n);
            done += n;
            return true;
        };
        for (uint32_t frag : i.db)
            if (!add(frag))
                return;
        for (int level = 0; level < 3 && done < i.size; level++)
            indirect(i.ib[level], level, add);
    }

    Bytes readFrag(uint64_t frag, size_t n)
    {
        Bytes b = readAt(base_ + frag * fsize_, n);
        if (b.size() != n)
            fail("read past end of image");
        return b;
    }

    template<typename F>
    bool indirect(uint32_t frag, int level, F& add)
    {
        uint32_t per = bsize_ / 4;
        if (!frag)
        {
            uint64_t n = 1;
            for (int k = 0; k <= level; k++)
                n *= per;
            for (uint64_t k = 0; k < n; k++)
                if (!add(0))
                    return false;
            return true;
        }
        Bytes b = readFrag(frag, bsize_);
        for (uint32_t k = 0; k < per; k++)
        {
            uint32_t p = get32(b.data() + 4 * k);
            if (level == 0 ? !add(p) : !indirect(p, level - 1, add))
                return false;
        }
        return true;
    }

    bool load(uint64_t base)
    {
        Bytes sb = readAt(base + SBLOCK_OFFSET, 1400);
        if (sb.size() < 1376)
            return false;
        Reader r(sb);
        if (r.u32(1372) != FS_MAGIC)
            return false;
        base_ = base;
        iblkno_ = r.u32(16);
        cgoffset_ = r.u32(24);
        cgmask_ = r.u32(28);
        bsize_ = r.u32(48);
        fsize_ = r.u32(52);
        frag_ = r.u32(56);
        ipg_ = r.u32(184);
        fpg_ = r.u32(188);
        if (!bsize_ || !fsize_ || !ipg_ || bsize_ % DINODE_SIZE)
            return false;
        return true;
    }

    uint64_t findPartition(std::optional<unsigned> part)
    {
        Bytes head = readAt(0, 512);
        if (head.size() < 2 || head[0] != 'E' || head[1] != 'R')
            return 0;   /* bare partition image */

        std::vector<std::pair<unsigned, uint64_t>> candidates;
        uint32_t count = 1;
        for (uint32_t blk = 1; blk <= count; blk++)
        {
            Bytes e = readAt(uint64_t(blk) * 512, 512);
            if (e.size() < 512 || e[0] != 'P' || e[1] != 'M')
                break;
            Reader r(e);
            count = r.u32(4);
            uint64_t start = uint64_t(r.u32(8)) * 512;
            std::string type(reinterpret_cast<const char*>(r.at(48, 32)), 32);
            type.resize(strnlen(type.c_str(), 32));
            if (type == "Apple_UNIX_SVR2" && load(start))
                candidates.emplace_back(blk, start);
        }
        if (part)
        {
            for (auto& [blk, start] : candidates)
                if (blk == *part)
                    return start;
            fail("partition " + std::to_string(*part) + " is not an FFS partition");
        }
        for (auto& [blk, start] : candidates)
            if (load(start) && lookup("/usr"))
                return start;
        if (candidates.empty())
            fail("no A/UX FFS partition in the partition map");
        return candidates.front().second;
    }
};

void makeDir(const std::string& path)
{
    if (mkdir(path.c_str(), 0755) != 0 && errno != EEXIST)
        fail("cannot create directory " + path);
}

void extract(FFS& fs, uint32_t ino, const std::string& dest)
{
    Inode i = fs.inode(ino);
    switch (i.mode & IFMT)
    {
        case IFDIR:
            makeDir(dest);
            for (auto& [name, child] : fs.listdir(i))
            {
                if (name == "." || name == "..")
                    continue;
                std::string safe = name;
                for (char& c : safe)
                    if (c == '/')
                        c = ':';
                extract(fs, child, dest + "/" + safe);
            }
            break;
        case IFREG:
        {
            writeFile(dest, fs.data(i), (i.mode & 0111) != 0);
            struct timeval tv[2] = {{i.mtime, 0}, {i.mtime, 0}};
            utimes(dest.c_str(), tv);
            break;
        }
        case IFLNK:
        {
            Bytes t = fs.data(i);
            std::string target(t.begin(), t.end());
            unlink(dest.c_str());
            if (symlink(target.c_str(), dest.c_str()) != 0)
                fail("cannot create symlink " + dest);
            break;
        }
        default:
            break;  /* devices, fifos, sockets */
    }
}

}

int main(int argc, char** argv)
{
    std::vector<std::string> args(argv + 1, argv + argc);
    std::optional<unsigned> part;
    for (size_t k = 0; k + 1 < args.size(); k++)
        if (args[k] == "--part")
        {
            part = unsigned(std::stoul(args[k + 1]));
            args.erase(args.begin() + long(k), args.begin() + long(k) + 2);
            break;
        }

    bool ok = (args.size() == 3 && args[1] == "ls") ||
              (args.size() == 4 && (args[1] == "get" || args[1] == "put"));
    if (!ok)
    {
        std::fprintf(stderr, "usage: auxfs [--part N] IMAGE ls PATH\n"
                             "       auxfs [--part N] IMAGE get PATH DEST\n"
                             "       auxfs [--part N] IMAGE put PATH SRC\n");
        return 2;
    }
    try
    {
        FFS fs(args[0], part, args[1] == "put");
        auto ino = fs.lookup(args[2]);
        if (!ino)
            fail("not found: " + args[2]);
        if (args[1] == "ls")
        {
            Inode d = fs.inode(*ino);
            if ((d.mode & IFMT) != IFDIR)
                fail(args[2] + " is not a directory");
            for (auto& [name, child] : fs.listdir(d))
            {
                Inode c = fs.inode(child);
                std::printf("%06o %10u  %s\n", c.mode, c.size, name.c_str());
            }
        }
        else if (args[1] == "put")
        {
            Inode i = fs.inode(*ino);
            if ((i.mode & IFMT) != IFREG)
                fail(args[2] + " is not a regular file");
            fs.overwrite(i, readFile(args[3]));
        }
        else
            extract(fs, *ino, args[3]);
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "auxfs: %s\n", ex.what());
        return 1;
    }
    return 0;
}

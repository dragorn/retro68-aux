#include "AuxFormats.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <sys/stat.h>

namespace aux
{

Bytes readFile(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        fail("cannot open " + path);
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void writeFile(const std::string& path, const Bytes& data, bool executable)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out)
        fail("cannot create " + path);
    out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    out.close();
    if (!out)
        fail("error writing " + path);
    if (executable)
        chmod(path.c_str(), 0755);
}

namespace ar
{

bool isArchive(const Bytes& data)
{
    return data.size() >= 8 && std::memcmp(data.data(), "!<arch>\n", 8) == 0;
}

std::vector<Member> read(const Bytes& data)
{
    std::vector<Member> out;
    std::string longNames;
    size_t p = 8;
    while (p + 60 <= data.size())
    {
        const char* h = reinterpret_cast<const char*>(data.data() + p);
        std::string name(h, 16);
        size_t size = std::strtoul(std::string(h + 48, 10).c_str(), nullptr, 10);
        p += 60;
        if (p + size > data.size())
            fail("truncated archive member " + name);

        while (!name.empty() && name.back() == ' ')
            name.pop_back();

        if (name == "/" || name == "__.SYMDEF" || name == "__.SYMDEF SORTED")
        {
            /* symbol index, rebuilt by ranlib */
        }
        else if (name == "//")
            longNames.assign(reinterpret_cast<const char*>(data.data() + p), size);
        else
        {
            if (name.size() > 1 && name[0] == '/' && isdigit(uint8_t(name[1])))
            {
                size_t off = std::strtoul(name.c_str() + 1, nullptr, 10);
                size_t end = longNames.find('\n', off);
                name = longNames.substr(off, end == std::string::npos ? end : end - off);
            }
            if (!name.empty() && name.back() == '/')
                name.pop_back();
            out.push_back({name, Bytes(data.begin() + p, data.begin() + p + size)});
        }
        p += size + (size & 1);
    }
    return out;
}

Bytes write(const std::vector<Member>& members)
{
    Writer w;
    w.bytes("!<arch>\n", 8);

    std::string longNames;
    std::vector<std::string> headerNames;
    for (const auto& m : members)
    {
        if (m.name.size() < 16)
            headerNames.push_back(m.name + "/");
        else
        {
            headerNames.push_back("/" + std::to_string(longNames.size()));
            longNames += m.name + "/\n";
        }
    }

    auto header = [&](const std::string& name, size_t size) {
        char h[61];
        std::snprintf(h, sizeof h, "%-16s%-12s%-6s%-6s%-8s%-10zu`\n",
                      name.c_str(), "0", "0", "0", "644", size);
        w.bytes(h, 60);
    };

    if (!longNames.empty())
    {
        header("//", longNames.size());
        w.bytes(longNames.data(), longNames.size());
        w.align(2);
    }
    for (size_t i = 0; i < members.size(); i++)
    {
        header(headerNames[i], members[i].data.size());
        w.bytes(members[i].data);
        if (w.pos() & 1)
            w.u8('\n');
    }
    return std::move(w.buf);
}

}

}

#include <cstdio>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

struct Global
{
    Global() { std::printf("PASS static constructor\n"); }
    ~Global() { std::printf("PASS static destructor\n"); }
};
static Global global;

int main()
{
    std::vector<std::string> words{"modern", "g++", "on", "A/UX"};
    std::map<std::string, int> lengths;
    for (const auto& w : words)
        lengths[w] = int(w.size());
    std::cout << "Hello from " << words[1] << " " << __VERSION__ << "\n";

    try
    {
        throw std::runtime_error("exception");
    }
    catch (const std::exception& e)
    {
        std::cout << "PASS caught " << e.what() << "\n";
    }
    std::cout << (lengths["A/UX"] == 4 ? "PASS" : "FAIL") << " std::map\n";
    return 0;
}

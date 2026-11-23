// Checks the parts of libstdc++ that lean on A/UX's libc.
#include <algorithm>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_map>
#include <vector>

static int failures;

static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "PASS " : "FAIL ") << what << "\n";
    if (!ok)
        ++failures;
}

struct Base
{
    virtual ~Base() = default;
    virtual int id() const { return 1; }
};

struct Derived : Base
{
    int id() const override { return 2; }
};

static void thrower(int n)
{
    if (n == 0)
        throw std::out_of_range("deep");
    thrower(n - 1);
}

int main()
{
    std::ostringstream os;
    os << std::fixed << std::setprecision(3) << 3.14159 << " " << 2.5f << " " << -1e10;
    check(os.str() == "3.142 2.500 -10000000000.000", "ostream floats: " + os.str());

    std::istringstream is("42 6.25 word");
    int i;
    double d;
    std::string w;
    is >> i >> d >> w;
    check(i == 42 && d == 6.25 && w == "word", "istream parsing");

    check(std::abs(std::sqrt(2.0) - 1.41421356) < 1e-6, "sqrt");
    check(std::abs(std::sin(1.0f) - 0.841471f) < 1e-5f, "sinf");
    check(std::abs(std::pow(2.0L, 10.0L) - 1024.0L) < 1e-9L, "powl");
    // A/UX's HUGE_VAL is DBL_MAX, what its libm returns on overflow
    check(std::isnan(std::nan("")) && std::isinf(INFINITY), "isnan/isinf");
    check(std::abs(std::hypot(3.0, 4.0) - 5.0) < 1e-12, "hypot");
    errno = 0;
    volatile double minus_one = -1;
    check(std::isnan(std::sqrt(minus_one)) && errno == EDOM, "sqrt(-1) is NaN with EDOM");

    check(std::to_string(-123) == "-123" && std::stoi("77") == 77, "to_string/stoi");
    check(std::abs(std::stod("2.5e3") - 2500.0) < 1e-9, "stod");
    char buf[32];
    auto r = std::to_chars(buf, buf + sizeof buf, 0.1);
    check(std::string(buf, r.ptr) == "0.1", "to_chars double");

    check(std::format("{:>6}|{:.2f}|{:#x}", "ab", 1.005, 255) == "    ab|1.00|0xff" ||
              std::format("{:>6}|{:.2f}|{:#x}", "ab", 1.005, 255) == "    ab|1.01|0xff",
          "std::format: " + std::format("{:>6}|{:.2f}|{:#x}", "ab", 1.005, 255));

    auto t0 = std::chrono::system_clock::now();
    auto secs = std::chrono::duration_cast<std::chrono::seconds>(t0.time_since_epoch()).count();
    check(secs > 700000000, "system_clock " + std::to_string(secs));
    auto s0 = std::chrono::steady_clock::now();
    check(std::chrono::steady_clock::now() >= s0, "steady_clock");

    namespace fs = std::filesystem;
    fs::path dir = "/tmp/cxxtest.dir";
    std::error_code ec;
    fs::remove_all(dir, ec);
    check(fs::create_directory(dir), "filesystem create_directory");
    {
        std::ofstream out(dir / "f.txt");
        out << "line one\nline two\n";
    }
    std::ifstream in(dir / "f.txt");
    std::string line;
    int lines = 0;
    while (std::getline(in, line))
        ++lines;
    check(lines == 2 && fs::file_size(dir / "f.txt") == 18, "fstream round trip");
    int entries = 0;
    for (auto& e : fs::directory_iterator(dir))
        entries += e.is_regular_file();
    check(entries == 1, "directory_iterator");
    check(fs::remove_all(dir) == 2 && !fs::exists(dir), "remove_all");

    try
    {
        fs::file_size("/nonexistent/file");
        check(false, "filesystem_error");
    }
    catch (const fs::filesystem_error& e)
    {
        check(e.code() == std::errc::no_such_file_or_directory, std::string("filesystem_error: ") + e.what());
    }

    std::mt19937 gen(12345);
    std::uniform_int_distribution<int> dist(1, 6);
    int sum = 0;
    for (int n = 0; n < 1000; ++n)
        sum += dist(gen);
    check(sum > 3000 && sum < 4000, "mt19937");
    try
    {
        std::random_device rd;
        unsigned a = rd(), b = rd();
        check(a != b, "random_device");
    }
    catch (const std::exception& e)
    {
        check(false, std::string("random_device: ") + e.what());
    }

    std::regex re(R"((\w+)@(\w+)\.com)");
    std::smatch m;
    std::string mail = "mail root@apple.com now";
    check(std::regex_search(mail, m, re) && m[2] == "apple", "regex");

    try
    {
        thrower(20);
    }
    catch (const std::out_of_range& e)
    {
        check(std::string(e.what()) == "deep", "exception through 20 frames");
    }

    std::unique_ptr<Base> b = std::make_unique<Derived>();
    check(dynamic_cast<Derived*>(b.get()) && b->id() == 2, "dynamic_cast/virtual");
    auto sp = std::make_shared<std::vector<int>>(std::vector<int>{5, 3, 9, 1});
    std::sort(sp->begin(), sp->end());
    check((*sp)[0] == 1 && (*sp)[3] == 9, "sort/shared_ptr");
    std::unordered_map<std::string, std::function<int(int)>> ops{
        {"double", [](int x) { return x * 2; }}, {"neg", [](int x) { return -x; }}};
    check(ops["double"](21) == 42 && ops["neg"](1) == -1, "unordered_map/function");

    std::cout << (failures ? "FAILED " : "ALL PASSED ") << failures << "\n";
    return failures != 0;
}

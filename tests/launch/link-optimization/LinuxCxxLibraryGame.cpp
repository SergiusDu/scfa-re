// A game program for the Linux C++ library test: an exception of the expected type is
// caught after crossing the C++ ABI, the unwinder, a separately compiled C callback and
// a frame of the system C library, a thread runs, and containers of the library are
// used. Linked by prove-linux-cxx-library.cmake with the bundle's headers and archives
// named in full. Each way back returns 7 only when its catch was reached with the
// exception it asked for; main returns 0 only when all of them did.
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

extern "C" int scfa_call_through_c(int (*function)());

namespace {

int catch_out_of_range()
{
    std::vector<std::string> words{"scfa", "library"};
    try {
        return static_cast<int>(words.at(2).size());
    } catch (const std::out_of_range& error) {
        return error.what()[0] != '\0' ? 7 : 1;
    }
}

int throw_runtime_error()
{
    throw std::runtime_error("through the C callback");
}

int catch_through_c()
{
    try {
        return scfa_call_through_c(&throw_runtime_error);
    } catch (const std::runtime_error& error) {
        return std::string(error.what()).find("C callback") != std::string::npos ? 7 : 1;
    }
}

extern "C" int throwing_compare(const void*, const void*)
{
    throw std::runtime_error("through libc");
}

int catch_through_libc()
{
    int values[2] = {2, 1};
    try {
        std::qsort(values, 2, sizeof(int), &throwing_compare);
    } catch (const std::runtime_error& error) {
        return std::string(error.what()).find("libc") != std::string::npos ? 7 : 1;
    }
    return 1;
}

} // namespace

int main()
{
    if (catch_out_of_range() != 7) {
        return 2;
    }
    if (catch_through_c() != 7) {
        return 3;
    }
    if (catch_through_libc() != 7) {
        return 4;
    }
    int value = 0;
    std::thread worker([&value] { value = catch_out_of_range(); });
    worker.join();
    return value == 7 ? 0 : 5;
}

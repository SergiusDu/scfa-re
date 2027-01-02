// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// scfa_library_parts: how long the parts of the C and C++ library take that the game calls most, built with the game's own
// options. `scfa benchmark --subject library` times two builds of it; it needs no file of the game, so every machine can.
// Prints a line `<part> <nanoseconds>` for each part.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md
//
// Each argument, order and size comes from a generator: a processor learns an order that repeats by heart, and then the
// library whose code guesses more looks faster than it is in a game.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <numeric>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

// What a part has computed goes here, so that the compiler cannot leave the work out.
volatile std::uint64_t gKept;
volatile double gKeptReal;

// From here on the compiler has to take what <memory> points to as read and written by somebody else: a copy that the next one covers is
// made all the same, a text is written and not only counted, and a block that nobody has written is not known to be zeros.
void SeenByOthers(const void* const memory)
{
    __asm__ volatile("" : : "r"(memory) : "memory");
}

// A generator of the same numbers in both builds (xorshift64).
class Generator {
public:
    std::uint32_t Below(const std::uint32_t limit)
    {
        mState ^= mState << 13;
        mState ^= mState >> 7;
        mState ^= mState << 17;
        return std::uint32_t((std::uint64_t(std::uint32_t(mState >> 32)) * limit) >> 32);
    }

private:
    std::uint64_t mState = 88172645463325252ull;
};

// Runs <work> for <count> rounds, three times after a short one that warms up, and prints the least time of a round: what
// else the machine does only ever adds.
template <class Work>
void Time(const char* const part, const std::uint64_t count, Work work)
{
    using Clock = std::chrono::steady_clock;
    work(count / 10 + 1);
    double least = 1e300;
    for (int i = 0; i < 3; ++i) {
        const auto start = Clock::now();
        work(count);
        const std::chrono::duration<double, std::nano> took = Clock::now() - start;
        least = std::min(least, took.count() / double(count));
    }
    std::printf("%s %.4f\n", part, least);
    std::fflush(stdout);
}

void TimeTexts()
{
    static const std::array<std::string, 8> Words = {
        "a", "unit", "of the army", "factory-ue", "/units/uel0001/uel0001_unit.bp", "12", "xy", "stands here"};
    // Adds to one text that has the room already, and starts it anew when it is long.
    const auto lengthen = [](const std::uint64_t count, auto add) {
        std::string text;
        text.reserve(4096);
        std::uint64_t sum = 0;
        for (std::uint64_t i = 0; i < count; ++i) {
            if (text.size() > 4000) {
                SeenByOthers(text.data());
                sum += text.size();
                text.clear();
            }
            add(text, i);
        }
        SeenByOthers(text.data());
        gKept = sum + text.size();
    };
    Time("append_literal", 20'000'000, [&](const std::uint64_t count) {
        lengthen(count, [](std::string& text, std::uint64_t) { text += " of the army"; });
    });
    Time("append_word", 20'000'000, [&](const std::uint64_t count) {
        Generator generator;
        lengthen(count, [&](std::string& text, std::uint64_t) { text += Words[generator.Below(8)]; });
    });
    Time("push_back", 50'000'000, [&](const std::uint64_t count) {
        lengthen(count, [](std::string& text, const std::uint64_t i) { text.push_back(char(i)); });
    });
    Time("build_text", 10'000'000, [](const std::uint64_t count) {
        Generator generator;
        std::uint64_t sum = 0;
        for (std::uint64_t i = 0; i < count; ++i) {
            std::string text = "entity ";
            text += Words[generator.Below(8)];
            text += " of the army";
            SeenByOthers(text.data());
            sum += text.size();
        }
        gKept = sum;
    });
}

void TimeMemory()
{
    static std::array<char, 1 << 17> from{};
    static std::array<char, 1 << 17> to{};
    // Sizes by chance up to <largest>, and starts that lie on no line.
    const auto blocks = [](const char* const part, const std::uint64_t rounds, const std::uint32_t largest, auto use) {
        Time(part, rounds, [=](const std::uint64_t count) {
            Generator generator;
            std::uint64_t sum = 0;
            SeenByOthers(from.data());
            for (std::uint64_t i = 0; i < count; ++i) {
                // One draw a line: the compiler orders the arguments of a call as it likes, and both builds need the same work.
                char* const target = to.data() + generator.Below(64);
                const char* const source = from.data() + generator.Below(64);
                const std::size_t size = 1 + generator.Below(largest);
                sum += use(target, source, size);
                SeenByOthers(to.data());
            }
            gKept = sum + std::uint8_t(to[std::size_t(sum % to.size())]);
        });
    };
    const auto copy = [](char* const a, const char* const b, const std::size_t size) { std::memcpy(a, b, size); return size; };
    const auto fill = [](char* const a, const char*, const std::size_t size) { std::memset(a, int(size & 1), size); return size; };
    const auto compare = [](const char* const a, const char* const b, const std::size_t size) { return std::size_t(std::memcmp(a, b, size) != 0); };
    blocks("copy_to_64", 50'000'000, 64, copy);
    blocks("copy_to_4096", 10'000'000, 4096, copy);
    blocks("copy_to_65536", 1'000'000, 65536, copy);
    blocks("fill_to_64", 50'000'000, 64, fill);
    blocks("fill_to_4096", 10'000'000, 4096, fill);
    to.fill(0);
    blocks("compare_equal_to_4096", 10'000'000, 4096, compare);
}

void TimeMaps()
{
    const auto search = [](const char* const part, const std::uint32_t size, const std::uint64_t rounds) {
        std::map<std::uint32_t, std::uint32_t> map;
        Generator generator;
        while (map.size() < size) {
            map.emplace(generator.Below(size * 4), std::uint32_t(map.size()));
        }
        Time(part, rounds, [&](const std::uint64_t count) {
            Generator same = generator; // each of the three rounds searches the same, as the least time of them counts
            std::uint64_t sum = 0;
            for (std::uint64_t i = 0; i < count; ++i) {
                const auto found = map.find(same.Below(size * 4));
                sum += found == map.end() ? 1 : found->second;
            }
            gKept = sum;
        });
    };
    search("map_of_30", 30, 20'000'000);
    search("map_of_1000", 1000, 10'000'000);
    search("map_of_50000", 50000, 2'000'000);
}

struct Base {
    virtual ~Base() = default;
    [[nodiscard]] virtual std::uint32_t Next(std::uint32_t x) const = 0;
};
template <int N>
struct Leaf final : Base {
    [[nodiscard]] std::uint32_t Next(const std::uint32_t x) const override { return x * (2 * N + 1) + N; }
};
struct Middle : Base {
    [[nodiscard]] std::uint32_t Next(const std::uint32_t x) const override { return x + 7; }
};
struct Deep final : Middle {
    [[nodiscard]] std::uint32_t Next(const std::uint32_t x) const override { return x ^ 5; }
};

void TimeObjects()
{
    constexpr std::uint32_t Count = 20000;
    std::vector<std::unique_ptr<Base>> objects;
    Generator kinds;
    for (std::uint32_t i = 0; i < Count; ++i) {
        switch (kinds.Below(5)) {
        case 0: objects.push_back(std::make_unique<Leaf<1>>()); break;
        case 1: objects.push_back(std::make_unique<Leaf<2>>()); break;
        case 2: objects.push_back(std::make_unique<Leaf<3>>()); break;
        case 3: objects.push_back(std::make_unique<Deep>()); break;
        default: objects.push_back(std::make_unique<Middle>());
        }
    }
    const auto each = [&](const std::uint64_t count, auto use) {
        Generator generator;
        std::uint32_t sum = 0;
        for (std::uint64_t i = 0; i < count; ++i) {
            sum = use(objects[generator.Below(Count)].get(), sum);
        }
        gKept = sum;
    };
    Time("virtual_call", 20'000'000, [&](const std::uint64_t count) {
        each(count, [](const Base* const object, const std::uint32_t sum) { return object->Next(sum); });
    });
    Time("dynamic_cast_to_leaf", 10'000'000, [&](const std::uint64_t count) {
        each(count, [](const Base* const object, const std::uint32_t sum) { return sum + (dynamic_cast<const Leaf<2>*>(object) != nullptr); });
    });
    Time("dynamic_cast_to_middle", 10'000'000, [&](const std::uint64_t count) {
        each(count, [](const Base* const object, const std::uint32_t sum) { return sum + (dynamic_cast<const Middle*>(object) != nullptr); });
    });
}

void TimeMathematics()
{
    const auto sum = [](const char* const part, auto function) {
        Time(part, 10'000'000, [=](const std::uint64_t count) {
            Generator generator;
            double total = 0.0;
            for (std::uint64_t i = 0; i < count; ++i) {
                total += double(function(generator));
            }
            gKeptReal = total;
        });
    };
    sum("pow", [](Generator& of) {
        const double base = 1.0 + of.Below(100000) * 1e-4;
        const double exponent = 0.3 + of.Below(1000) * 1e-3;
        return std::pow(base, exponent);
    });
    sum("exp", [](Generator& of) { return std::exp(of.Below(100000) * 1e-4); });
    sum("log", [](Generator& of) { return std::log(1.0 + of.Below(100000) * 1e-4); });
    sum("sin_and_cos", [](Generator& of) { const double x = of.Below(100000) * 1e-4; return std::sin(x) + std::cos(x); });
    sum("sinf_and_cosf", [](Generator& of) { const float x = float(of.Below(100000)) * 1e-4F; return std::sin(x) + std::cos(x); });
}

struct Fault {
    std::uint32_t code;
};

[[gnu::noinline]] std::uint32_t ThrowFrom(const std::uint32_t depth, const std::uint32_t code)
{
    if (depth == 0) {
        throw Fault{code};
    }
    const std::uint32_t below = ThrowFrom(depth - 1, code);
    SeenByOthers(&depth); // work behind the call: without it the compiler makes a loop, and nothing is thrown through three frames
    return below + 1;
}

void TimeExceptions()
{
    Time("throw_from_depth_3", 100'000, [](const std::uint64_t count) {
        Generator generator;
        std::uint64_t sum = 0;
        for (std::uint64_t i = 0; i < count; ++i) {
            try {
                sum += ThrowFrom(3, generator.Below(1000));
            } catch (const Fault& fault) {
                sum += fault.code;
            }
        }
        gKept = sum;
    });
}

} // namespace

int main()
{
    // Calls no library, so both builds have to take the same time here. Do they not, the rest says nothing.
    Time("generator_alone", 50'000'000, [](const std::uint64_t count) {
        Generator generator;
        std::uint64_t sum = 0;
        for (std::uint64_t i = 0; i < count; ++i) {
            sum += generator.Below(1000);
        }
        gKept = sum;
    });
    Time("steady_clock", 20'000'000, [](const std::uint64_t count) {
        std::uint64_t sum = 0;
        for (std::uint64_t i = 0; i < count; ++i) {
            sum += std::uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());
        }
        gKept = sum;
    });
    TimeTexts();
    TimeMemory();
    TimeMaps();
    TimeObjects();
    TimeMathematics();
    TimeExceptions();
    return 0;
}

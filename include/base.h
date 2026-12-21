#pragma once

// The idea is to include many things and support wide lexicon while maybe sacrificing some
// compilation speed. End-users of this header should consider adjusting it to their own needs.

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <format>
#include <utility>
#include <string>
#include <cctype>
#include <algorithm>
#include <unordered_map>
#include <optional>
#include <fstream>
#include <sstream>
#include <cassert>

using std::make_shared;
using std::shared_ptr;
using std::vector;
using std::error_code;
using std::unordered_map;
using std::byte;

const double infinity = std::numeric_limits<double>::infinity();
const double pi = 3.1415926535897932385;

// Signed integers
using i8  = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

// Unsigned integers
using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// Pointer-sized integers
using isize = std::ptrdiff_t;
using usize = std::size_t;

// Floating-point types
using f32 = float;
using f64 = double;

// Compile-time checks to guarantee exact floating-point sizes
static_assert(sizeof(f32) == 4, "f32 must be 32 bits");
static_assert(sizeof(f64) == 8, "f64 must be 64 bits");

using str = std::string;

#define Check(expr) do { if (!(expr)) return false; } while (0)
// maybe, in future:
// #define CHECK_LOG(expr) do { if (!(expr)) { Log(#expr); return false; } } while (0)

#define Checkc(expr) do { if (!(expr)) return 1; } while (0)

// like 37,585,282
inline str NiceU64(u64 n) {
	str s = std::to_string(n);
	for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) {
		s.insert(static_cast<usize>(i), ",");
	}
	return s;
}

// Type-safe formatted logging to stderr (with automatic newline)
// @todo: change it to faster and less overhead lib
template <typename... Args>
inline void Log(std::format_string<Args...> fmt, Args&&... args) {
    str msg = std::format(fmt, std::forward<Args>(args)...);
    std::fprintf(stderr, "%s\n", msg.c_str());
}

inline str Trim(const str& s) {
    usize a = 0, b = s.size();
    // cast to unsigned char, isspace on negative char is UB
    while (a < b && std::isspace((unsigned char)s[a]))   ++a;
    while (b > a && std::isspace((unsigned char)s[b-1])) --b;
    return s.substr(a, b - a);
}



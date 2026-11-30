#ifndef _SBE_APP_DECIMAL_H_
#define _SBE_APP_DECIMAL_H_

#include <inttypes.h>
#include <unistd.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

struct Decimal {
    int64_t mantissa;
    int8_t exponent;
};

// Formats `mantissa * 10^exponent` as a plain decimal string, e.g. {12345, -2} -> "123.45".
inline std::string to_string(const Decimal& val) {
    if (val.exponent >= 0) {
        auto value = std::to_string(val.mantissa);
        value.append(val.exponent, '0');
        return value;
    }
    auto buffer = std::array<char, 64>{};
    const auto sign = (val.mantissa < 0) ? "-" : "";
    const auto mantissa = (val.mantissa < 0) ? -val.mantissa : val.mantissa;
    const auto exponent = -val.exponent;
    using mantissa_type = decltype(mantissa);
    auto divisor = mantissa_type{1};
    using exponent_type = decltype(exponent);
    for (auto i = exponent_type{0}; i < exponent; ++i) {
        divisor *= 10;
    }
    const auto whole_part = mantissa / divisor;
    const auto frac_part = mantissa % divisor;
    if (std::snprintf(buffer.data(), buffer.size(), "%s%" PRIi64 ".%0*" PRIi64, sign, whole_part,
                      exponent, frac_part) < 0) {
        fprintf(stderr, "Unexpected error printing decimal\n");
        exit(1);
    }
    return std::string{buffer.data()};
}

#endif

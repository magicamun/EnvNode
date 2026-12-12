#pragma once

#include <cstddef>
#include <cstdint>

namespace EnvNode {

class InstanceUuid {
public:
    static constexpr size_t Size = 16;

    static void generate(uint8_t (&value)[Size]);
    static bool assigned(const uint8_t (&value)[Size]);
    static void format(const uint8_t (&value)[Size], char (&text)[37]);

    // Converts 128 random bits into an RFC 9562 UUID version 4.
    static void makeVersion4(uint8_t (&value)[Size]);
};

} // namespace EnvNode

#include "InstanceUuid.h"
#include "RandomBytes.h"

namespace EnvNode {

void InstanceUuid::generate(uint8_t (&value)[Size]) {
    fillRandomBytes(value, Size);
    makeVersion4(value);
}

bool InstanceUuid::assigned(const uint8_t (&value)[Size]) {
    for (const auto byte : value) if (byte != 0) return true;
    return false;
}

void InstanceUuid::format(const uint8_t (&value)[Size], char (&text)[37]) {
    const char digits[] = "0123456789abcdef";
    size_t index = 0;
    for (size_t i = 0; i < Size; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) text[index++] = '-';
        text[index++] = digits[value[i] >> 4];
        text[index++] = digits[value[i] & 15];
    }
    text[index] = 0;
}

void InstanceUuid::makeVersion4(uint8_t (&value)[Size]) {
    value[6] = static_cast<uint8_t>((value[6] & 0x0F) | 0x40);
    value[8] = static_cast<uint8_t>((value[8] & 0x3F) | 0x80);
}

} // namespace EnvNode

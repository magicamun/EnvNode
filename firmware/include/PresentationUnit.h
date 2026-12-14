#pragma once

#include <stdint.h>

namespace EnvNode {

enum class PresentationUnit : uint8_t {
    None = 0,
    DegreeCelsius = 1,
    DegreeFahrenheit = 2,
    Pascal = 3,
    Hectopascal = 4,
    Kilopascal = 5,
    InchMercury = 6,
    Percent = 7,
    WattPerSquareMetre = 8,
    Ratio = 9,
    Millimeter = 10,
    Metre = 11,
    Centimetre = 12,
    GramPerCubicMetre = 13,
    Degree = 14,
    Hertz = 15,
    Kilohertz = 16,
    Ampere = 17,
    Volt = 18,
    Litre = 19,
};

} // namespace EnvNode

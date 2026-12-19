// EnvNode: see repository LICENSE.
#pragma once
#include "IdentityRecordCrc.h"
#include <cstring>

namespace EnvNode {
namespace LegacyWeatherMap {
inline void store32(uint8_t* out, uint32_t n) {
    for (unsigned i=0; i<4; ++i) out[i] = n >> (8*i);
}
inline void seal(uint8_t* header, size_t length) {
    header[6] = length;
    header[7] = length >> 8;
    store32(header+12, calculateIdentityRecordCrc32(header+24, length));
    store32(header+16, calculateIdentityRecordCrc32(header, 16));
}
// Weather 0.4 port map from 054989f, with serial WX04. Independent of the v3 encoder.
inline size_t install(uint8_t* header, unsigned version) {
    const uint8_t weather[] = {
        138,1,1,130,0,4,111,69,110,118,78,111,100,101,32,87,101,97,
        116,104,101,114,131,0,8,11,100,87,88,48,52,144,130,4,15,130,
        5,15,130,13,15,130,14,15,130,16,15,130,17,15,130,24,27,15,
        130,18,15,130,19,15,130,23,15,130,24,32,24,31,130,24,33,24,
        31,130,24,34,16,130,24,35,16,130,24,36,16,130,24,39,16,130,
        131,0,21,22,131,1,24,25,24,26,129,134,0,24,82,24,33,13,
        5,245,131,18,19,23
    };
    memset(header, 0, 24);
    memcpy(header, "ENPM", 4);
    header[4] = 1;
    header[5] = 24;
    store32(header+8, 1);
    auto* data = header+24;
    memcpy(data, weather, sizeof(weather));
    size_t length = sizeof(weather);
    if (version == 2) {
        const uint8_t manufacturing[] = {0x82,0x63,'B','4','2',0x6a,'2','0','2','6','-','1','0','-','2','9'};
        data[0] = 0x8b;
        data[1] = 2;
        memcpy(data+length, manufacturing, sizeof(manufacturing));
        length += sizeof(manufacturing);
    }
    seal(header, length);
    return length;
}
}
}

// EnvNode: see repository LICENSE.
#include "InstanceUuidWebText.h"
#include "InstanceUuid.h"
namespace EnvNode {
String descriptorUuid(const uint8_t (&value)[16]) {
    char text[37];
    InstanceUuid::format(value, text);
    return String(text);
}
}

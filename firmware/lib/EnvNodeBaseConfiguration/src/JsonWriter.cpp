#include "JsonWriter.h"

namespace EnvNode {

void appendJsonString(String& output, const char* value) {
    writeJsonString(output, value);
}

} // namespace EnvNode

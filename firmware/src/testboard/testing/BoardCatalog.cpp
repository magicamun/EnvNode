// EnvNode: see repository LICENSE.
#include "MeasurementPolicy.h"
#include <cstring>
namespace EnvNode { namespace Testing {
#include "LocalBoards.inc"
size_t boardCount() { return sizeof(boards) / sizeof(boards[0]); }
const BoardDefinition* boardAt(size_t index) {
    return index < boardCount() ? boards[index] : nullptr;
}
const BoardDefinition* findBoard(const char* id) {
    if (id) for (size_t i = 0; i < boardCount(); ++i)
        if (!strcmp(boardAt(i)->id, id)) return boardAt(i);
    return nullptr;
}
} }

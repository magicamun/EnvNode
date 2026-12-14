// EnvNode: see repository LICENSE.
#pragma once
#include <cstring>
#include <initializer_list>
#include "testing/MeasurementPolicy.h"
// Independent regression fixtures. Never linked into the device catalog.
namespace Historical {
using namespace EnvNode::Testing;
#include "testing/WeatherDefinition.inc"
#include "testing/MiniDefinition.inc"
#include "testing/Weather03Definition.inc"
#include "testing/Mini09Definition.inc"
#include "testing/Mini010Definition.inc"
#include "testing/Weather04Definition.inc"
inline const BoardDefinition* reference(const char* id) {
    for (auto board : {&WeatherBoard, &MiniBoard, &Weather03Board, &Mini09Board,
                       &Mini010Board, &Weather04Board})
        if (!strcmp(id, board->id)) return board;
    return findBoard(id);
}
}

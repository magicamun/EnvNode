// EnvNode: see repository LICENSE.
#pragma once
#include "InternalDataHeap.h"

namespace EnvNode {
inline unsigned webFreeHeap8() { return freeInternalHeap8(); }
inline unsigned webLargestHeap8() { return largestInternalHeap8(); }
}

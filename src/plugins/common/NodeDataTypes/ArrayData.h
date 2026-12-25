#pragma once

// REQ-SW-PL-112: generic typed container (`Array<T>`).
//
// The class lives in QtNodesCore (include/QtNodes/internal/ArrayData.hpp) so
// DataFlowGraphModel can construct it during the scalar T -> Array<T>(1)
// auto-wrap without depending on daqster. This header re-exports it under the
// usual public NodeDataTypes include path:
//
//     #include "NodeDataTypes/ArrayData.h"   // ArrayData (global alias)
#include <QtNodes/ArrayData>

using ArrayData = QtNodes::ArrayData;

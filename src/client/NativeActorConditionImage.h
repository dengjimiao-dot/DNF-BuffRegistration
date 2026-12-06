#pragma once
#include "NativeSetCountImage.h"
namespace buffreg::client {
// Fixed native lower-predicate code/data builder; no executable allocation.
// stateAddress is a shared private byte for preparation, or the bound actor's
// original5F00 for formal event execution. The original compare/clear is reused;
// never replay a copy-back operation after native callbacks.
// mixedGetter has the original +A58 thiscall ABI and must forward Original slots.
NativeSetCountImage BuildNativeActorConditionImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t stateAddress,std::uint32_t mixedGetter);
}

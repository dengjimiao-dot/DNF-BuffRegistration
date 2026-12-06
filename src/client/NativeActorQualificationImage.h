#pragma once
#include "NativeSetCountImage.h"
namespace buffreg::client {
// Code/data builder only. One private native 0x38-byte map per actor/cast view.
// Host constructs/destroys that map natively and holds actor, sources and code.
// Optional lowerCondition replaces only native017FA1D0 with a same-ABI entry.
// Zero keeps the native child; host must not confuse that with full isolation.
// Does not establish native object ownership or business-state commit semantics.
NativeSetCountImage BuildNativeActorQualificationImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t generationAddress,std::uint32_t nativeMapAddress,
 std::uint32_t lowerCondition=0);
}

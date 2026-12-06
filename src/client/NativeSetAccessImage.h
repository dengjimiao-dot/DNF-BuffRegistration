#pragma once
#include "NativeSetCountImage.h"
namespace buffreg::client {
// Preserve native +1C0 predicates as well as +1BC attribute access. The native
// getter is not a pure count/selector pair: predicates also call set count.
NativeSetCountImage BuildNativeSetAccessImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t privateCountGetter,std::uint32_t ownedAttributeSelector);
}

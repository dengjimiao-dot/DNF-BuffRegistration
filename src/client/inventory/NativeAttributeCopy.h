#pragma once
#include "NativeAttributeSnapshot.h"
namespace buffreg::client::inventory {
// Only ownership adaptation for the original attribute APIs. No property/effect
// formula is interpreted. Original Copy aliases +874; original Destroy owns it.
struct AttributeCopyApi {
    AttributeCall (*construct)(std::uintptr_t)=nullptr;
    AttributeCall (*copy)(std::uintptr_t,std::uintptr_t)=nullptr;
    AttributeCall (*destroy)(std::uintptr_t)=nullptr;
    AttributeCall (*allocate)(std::size_t,std::uintptr_t&)=nullptr;
    AttributeCall (*release)(std::uintptr_t)=nullptr;
    bool (*readPointer)(std::uintptr_t,std::uintptr_t&)noexcept=nullptr;
    bool (*writePointer)(std::uintptr_t,std::uintptr_t)noexcept=nullptr;
};
// Target is freshly default constructed and source is held stable by the caller.
// Cycles, unknown pointers and excessive nesting are unsupported and must fall
// back before calculation. Native faults prohibit speculative cleanup/retry.
AttributeCall CopyOwnedAttribute(const AttributeCopyApi&,std::uintptr_t target,std::uintptr_t source)noexcept;
using NativeAttributeTransform=AttributeCall(*)(std::uintptr_t item,std::uintptr_t target,unsigned tag);
// Original transform may clear874 without destroying the previously owned child.
// Reconcile only unchanged/cleared ownership; any new pointer is quarantined.
AttributeCall CopyModeAdjustedAttribute(const AttributeCopyApi&,NativeAttributeTransform,
    std::uintptr_t target,std::uintptr_t source,std::uintptr_t item,unsigned tag)noexcept;
}

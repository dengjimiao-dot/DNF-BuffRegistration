#pragma once
#include "NativeSetCountImage.h"
namespace buffreg::client {
struct NativeItemConditionCache {
 std::uint32_t generation;unsigned char result=0;
 explicit NativeItemConditionCache(std::uint32_t nativeGeneration):generation(~nativeGeneration){}
};
// Original item+158 body. Isolate only its per-item cache and synchronous owner
// getter. This is distinct from actor+744 and does not certify its child calls.
NativeSetCountImage BuildNativeItemConditionImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t privateCache,std::uint32_t effectiveOwnerGetter);
}

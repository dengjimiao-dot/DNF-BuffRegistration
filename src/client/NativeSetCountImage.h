#pragma once
#include <cstdint>
#include <vector>
namespace buffreg::client {
struct NativeSetCountCache {
 std::uint32_t generation,count=0;
 explicit NativeSetCountCache(std::uint32_t nativeGeneration):generation(~nativeGeneration){}
};
enum class SetCountImageStatus {Ready,InvalidAddress,IncompatibleCode};
struct NativeSetCountImage {
 SetCountImageStatus status=SetCountImageStatus::IncompatibleCode;
 std::vector<unsigned char> bytes;
};
// A narrow copy of ONE verified native function. No native calls, executable
// allocation or patch installation here. The source object stays the real item.
// Each image/cache pair is owned by exactly one item and one frozen cast view.
// Optional effectiveOwnerAddress points to a stable32-bit caster cell, not a
// copied actor. Host retains cell/actor and keeps Original source reads native.
NativeSetCountImage BuildNativeSetCountImage(const std::vector<unsigned char>& original,
 std::uint32_t imageBase,std::uint32_t cacheAddress,std::uint32_t mixedSourceGetter,
 std::uint32_t itemConditionGetter=0,std::uint32_t effectiveOwnerAddress=0);
}

namespace buffreg::client {
NativeSetCountImage BuildNativeSetActivationImage(const std::vector<unsigned char>&,std::uint32_t base,std::uint32_t getter724,std::uint32_t getter718);
}

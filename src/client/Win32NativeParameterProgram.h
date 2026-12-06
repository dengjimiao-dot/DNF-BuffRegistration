#pragma once
#include "NativeEquipmentParameterConsumer.h"
#include "NativeEquipmentEventConsumer.h"
#include <vector>
namespace buffreg::client {
struct NativeEventItemReadProgram {
 std::uintptr_t condition=0,count=0;std::shared_ptr<const void> lease;
 explicit operator bool()const noexcept{return condition && count && static_cast<bool>(lease);}
};
NativeEventItemReadProgram BuildWin32NativeEventItemReadProgram(const std::vector<unsigned char>& condition,
 const std::vector<unsigned char>& count,std::uint32_t actor,std::uint32_t nativeGeneration);
NativeEventProgram BuildWin32NativeEventProgram(const std::vector<unsigned char>& original);
// Allocates code ONLY in the host process. No patching/remote process access.
// Exact archived original bytes are required; already-detoured bytes fail hash checks.
NativeParameterProgram BuildWin32NativeParameterProgram(const std::vector<unsigned char>& enumeration,
 const std::vector<unsigned char>& item);
struct NativeItemReadProgram {
 std::uintptr_t condition=0,sets=0;std::shared_ptr<const void> lease;
 explicit operator bool()const noexcept{return condition && sets && static_cast<bool>(lease);}
};
// Per-item/per-cast original condition/count/access bodies + private cache state.
// Does not itself establish native actor qualification or hold real game items.
NativeItemReadProgram BuildWin32NativeItemReadProgram(const std::vector<unsigned char>& condition,
 const std::vector<unsigned char>& count,const std::vector<unsigned char>& sets,std::uint32_t actor,std::uint32_t nativeGeneration);
// originalBridge and its lease come from the host detour; never a user-supplied address.
// This supplies dynamic native calls, not source/actor ownership or qualification.
std::shared_ptr<const NativeParameterCalls> MakeWin32NativeParameterCalls(std::uintptr_t originalBridge,
 std::shared_ptr<const void> bridgeLease);
}

namespace buffreg::client {
// Runs the verified native set flag builder on OWNED calculation items only.
bool PrepareNativeSetActivity(std::uintptr_t actor,const std::array<std::uintptr_t,32>& clones,std::array<unsigned char,32>& active,const std::vector<unsigned char>& countSeed)noexcept;
}

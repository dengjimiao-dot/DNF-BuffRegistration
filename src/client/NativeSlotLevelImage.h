#pragma once
#include <cstdint>
#include <vector>
namespace buffreg::client {
enum class NativeSlotLevelImageCode {InvalidInput,Ready,IncompatibleCode};
struct NativeSlotLevelBindings {
 // stdcall(frame,actor,slot) -> pointer. Native slot24 gate stays original.
 std::uintptr_t main=0,fallback=0;
 // stdcall(frame,item) -> bool/pointer. These reads must use the final view.
 std::uintptr_t condition=0,base=0,set=0,extra=0;
 // stdcall(frame), stdcall(frame,attribute). No level effects during collection.
 std::uintptr_t source3=0,capture=0;
};
struct NativeSlotLevelImage {NativeSlotLevelImageCode code=NativeSlotLevelImageCode::InvalidInput;std::vector<unsigned char> bytes;};
// Private cdecl(frame) entry: frame+0 belongs to caller context, frame+4 status;
// actor at-14, current slot at-1C, item at-10. Caller owns >=A0 bytes before it.
// Status0 means continue. Any nonzero callback status immediately exits without
// more sources. External native helpers remain original; this is not a host.
NativeSlotLevelImage BuildNativeSlotLevelImage(const std::vector<unsigned char>& original,std::uintptr_t imageBase,const NativeSlotLevelBindings&);
}

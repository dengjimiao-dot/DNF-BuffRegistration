#pragma once
#include <cstdint>
#include <memory>
#include <vector>
namespace buffreg::client {
constexpr unsigned NativeLevelModeProgramBytes=0x2000;
enum class NativeLevelModeStatus {Ready,InvalidState,IncompatibleCode,AllocationFailed,ProtectionFailed};
// Host must capture native mode and native RTTI result first. A missing or
// unresolved component is not the same thing as a known failed native cast.
// This is a copied list from one mode component, never equipment interpretation.
struct NativeLevelModeSnapshot {bool mode=false,castKnown=false,castAccepted=false;std::vector<std::uint32_t> skills;};
struct NativeLevelModeProgram {
 NativeLevelModeStatus status=NativeLevelModeStatus::InvalidState;
 std::uintptr_t entry=0;std::shared_ptr<const void> lease;std::size_t bytes=0;
 explicit operator bool()const noexcept{return status==NativeLevelModeStatus::Ready && entry && lease;}
};
// Own-process code/data only. No game lookup, factory, RTTI or native object call
// happens here. The caller retains the lease through every native consumption.
NativeLevelModeProgram BuildNativeLevelModeProgram(const std::vector<unsigned char>& original,const NativeLevelModeSnapshot&,std::uintptr_t preferred=0);
}

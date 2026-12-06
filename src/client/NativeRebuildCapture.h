#pragma once
#include "NativeBuff38CastRead.h"
namespace buffreg::client {
enum class NativeRebuildReadCode {Observed,Disabled,Busy,NoCompletedRebuild,NotCurrentTarget,GenerationChanged,ReadFailed,LevelChanged};
struct NativeRebuildObservation {
 NativeRebuildReadCode code=NativeRebuildReadCode::NoCompletedRebuild;
 std::uintptr_t actor=0,sourceSkill=0;std::uint64_t sequence=0;std::uint32_t generation=0;
 unsigned learned=0,preEquipment=0,finalEffective=0;
 // A completed stage observation never certifies the full preparation baseline.
 bool completeBaselineCertified=false;
};
bool InstallNativeRebuildCapture();bool StopNativeRebuildCapture()noexcept;
NativeRebuildObservation ReadObservedNativeRebuild(std::uintptr_t actor,std::uintptr_t sourceSkill)noexcept;
}

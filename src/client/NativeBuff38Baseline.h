#pragma once
#include "NativeEquipmentLevelRetry.h"
#include "NativeRebuildCapture.h"
namespace buffreg::client {
using NativeObservedRebuildReader=NativeRebuildObservation(*)(std::uintptr_t,std::uintptr_t)noexcept;
enum class Buff38BaselineCode {Observed,InvalidArgument,NotTarget,Unavailable,ChangedDuringRead,NativeFault};
// Only observes a current natural receipt and original levels/class context.
// Returns baselineCertified=false; it never treats a receipt as a full proof.
Buff38BaselineCode ReadBuff38NativeBaseline(SkillOps&,NativeBuff38IdentityBlock,NativeObservedRebuildReader,
 std::uintptr_t actor,std::uintptr_t sourceSkill,std::uint64_t revision,PreparationRequest&);
// Apply the owned worn source list through original native SkillOps on a fresh
// control object and compare with the unchanged current original skill. No
// event dispatch or mutation of the source skill/request occurs.
NativeBaselineValidationCode VerifyBuff38NativeBaseline(SkillOps&,NativeBuff38IdentityBlock,NativeObservedRebuildReader,const PreparationRequest&);
}

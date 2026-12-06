#pragma once
#include "NativeEquipmentLevelViews.h"
#include "NativeBuff38CastRead.h"
namespace buffreg::client {
enum class NativeRoleManagerReadCode {Ready,InvalidInput,WrongThread,StaleContext,ReadFailed,ChangedDuringRead,CopyFailed,NativeFault};
struct NativeRoleManagerSnapshot {
 NativeRoleManagerReadCode code=NativeRoleManagerReadCode::InvalidInput;
 std::uintptr_t actor=0,sourceSkill=0;std::uint64_t revision=0;
 NativeRoleManagerView manager;
};
// Synchronous borrow from the original global manager, with owned attributes.
// No native manager/source ownership is inferred from the captured addresses.
class NativeRoleManagerReader {
public:
 struct State;explicit NativeRoleManagerReader(std::shared_ptr<State>);
 NativeRoleManagerSnapshot Capture(const NativeActorQualificationInput&,std::uintptr_t sourceSkill,std::uint64_t revision,inventory::NativeAttributeSnapshotter&)const;
private:std::shared_ptr<State> state_;
};
std::unique_ptr<NativeRoleManagerReader> OpenNativeRoleManagerReader(NativeBuff38IdentityBlock=nullptr);
bool BindNativeRoleManagerSnapshot(const NativeRoleManagerSnapshot&,NativeLevelViewInput&,NativeLevelViewInput&);
struct NativeBuff38SharedLevelInputResult {
 bool ready=false;NativeActorLevelStateCode stateCode=NativeActorLevelStateCode::InvalidInput;
 NativeRoleManagerReadCode managerCode=NativeRoleManagerReadCode::InvalidInput;
};
// Read once at cast start and bind owned state/manager data to both views.
NativeBuff38SharedLevelInputResult CaptureAndBindNativeBuff38SharedLevelInputs(const NativeActorQualificationInput&,
 std::uintptr_t sourceSkill,std::uint64_t revision,const NativeActorLevelStateRowsReader&,const NativeRoleManagerReader&,
 inventory::NativeAttributeSnapshotter&,NativeLevelViewInput&,NativeLevelViewInput&);
// Existing native services, owned by the normal game-thread host.
struct NativeBuff38LevelServices {
 SkillOps& skills;NativeSlotCollector& slots;NativeRoleCollector& roles;
 NativeActorLevelStateRowsReader& states;NativeRoleManagerReader& managers;NativeLevelModeReader& modes;
 inventory::NativeAttributeSnapshotter& attributes;const std::vector<unsigned char>& finalizerCode;
};
// Concrete detailed collector for the normal host: reads actual shared inputs
// and native mode, then creates the two working skills and ordered sources.
NativeLevelReadResult CaptureBuff38NativeLevels(const PreparationRequest&,const NativeEquipmentAssembly&,
 const NativeActorQualificationInput&,std::uint64_t roleEpoch,std::uint64_t readEpoch,NativeBuff38LevelServices&,
 const NativeLevelViewInput& worn,const NativeLevelViewInput& selected);

}

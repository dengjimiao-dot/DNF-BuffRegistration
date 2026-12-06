#pragma once
#include "NativeRoleProducerProgram.h"
#include "NativeRoleRows.h"
#include "inventory/NativeInstanceSnapshot.h"
#include "NativeEquipmentParameterConsumer.h"
#include <functional>
#include <string>
namespace buffreg::client {
struct NativeRoleSource {
 unsigned slot=32;std::uintptr_t item=0,observedInstance=0;std::shared_ptr<const void> itemLease;
 inventory::NativeAttributeSnapshot base;
 inventory::NativeInstanceSnapshot frozenInstance;bool nativeCallBorrowed=false;
};
struct NativeRoleReplacement {bool replace=false;NativeRoleSource source;};
struct NativeRoleManagerView {
 std::uintptr_t manager=0,source=0;std::shared_ptr<const void> managerLease,sourceLease;
 bool attributesCaptured=false;inventory::NativeAttributeSnapshot attributes;
 std::shared_ptr<const NativeParameterContext> parameterContext;
 // Short original-global-manager borrow during synchronous level collection.
 // This callback validates the source; it does not extend native object life.
 std::function<bool()> current;
};
class NativeRoleCalls {
public:
 virtual ~NativeRoleCalls()=default;
 virtual std::uintptr_t RoleAt(std::uintptr_t actor,unsigned slot)=0;
 virtual bool SpecialAllowed(std::uintptr_t actor)=0;
 virtual std::uintptr_t Owner(std::uintptr_t item)=0;
 virtual std::uintptr_t Base(std::uintptr_t item)=0;
 virtual std::uintptr_t Instance(std::uintptr_t item)=0;
 virtual std::uintptr_t WornSet(std::uintptr_t item)=0;
 virtual std::uintptr_t ManagerSource(std::uintptr_t manager)=0;
};
std::shared_ptr<NativeRoleCalls> MakeWin32NativeRoleCalls();
struct NativeRoleInput {
 std::uintptr_t actor=0,sourceSkill=0,workingSkill=0;std::uint64_t revision=0;
 unsigned job=0,grow=1,skill=38;
 // inputsGuard owns the copied input arrays. Native actor/item/manager
 // access uses either real leases or the explicit synchronous call borrow.
 std::shared_ptr<const void> actorLease,workingSkillLease,inputsGuard;
 std::array<NativeRoleReplacement,32> replacements{};std::vector<NativeRoleSource> originals;
 EquipmentParameterBinding parameters;NativeRoleManagerView manager;
 std::shared_ptr<NativeRoleCalls> calls;std::function<bool()> current;bool nativeCallBorrowed=false;
};
enum class NativeRoleCaptureCode {Ready,RetrySlot,Rejected,InvalidInput,WrongThread,Closed,Disabled,AllocationFailed,CppFailure,NativeFault,Busy};
struct NativeRoleCapture {NativeRoleCaptureCode code=NativeRoleCaptureCode::InvalidInput;unsigned failedSlot=32,tailCalls=0;std::string reason;NativeLevelSource rows;};
struct NativeRoleCollectorInspection {std::size_t active=0,quarantined=0;bool disabled=false,closed=false;};
NativeRoleProducerBindings NativeRoleCallbackBindings()noexcept;
NativeRoleProducerProgram BuildBoundNativeRoleProducerProgram(const std::array<std::vector<unsigned char>,4>&,std::uintptr_t preferred=0);
// Produces only5F04 native rows.557C/finalizer and the full skill cast remain
// separate. Snapshotter outlives this owner and returned row leases.
class NativeRoleCollector {
public:
 NativeRoleCollector(NativeRoleProducerProgram,NativeRoleRowProgram,inventory::NativeAttributeSnapshotter&);~NativeRoleCollector();
 NativeRoleCollector(const NativeRoleCollector&)=delete;NativeRoleCollector& operator=(const NativeRoleCollector&)=delete;
 NativeRoleCapture Capture(const NativeRoleInput&);
 // Derive registered sources from the final parameter context, never a second caller list.
 NativeRoleCapture CapturePrepared(const NativeRoleInput&);bool Stop()noexcept;NativeRoleCollectorInspection Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}

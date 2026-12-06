#pragma once
#include "NativeEquipmentLevelPreparation.h"
#include <array>
#include <functional>
#include <string>
namespace buffreg::client {
struct NativeLevelAttemptInputs {
 // Owns this attempt's source descriptors and their real leases, not an
 // invented native actor/item ownership token.
 std::shared_ptr<const void> sourceContext;
 // Actual factory-produced control, rebuilt independently on every attempt.
 EquipmentParameterBinding wornParameters;
 PreparedActorQualification qualification;
 std::vector<HeldOriginalParameterItem> originalParameters;
 std::array<HeldParameterItem,::buffreg::RegistrationSlotCount> parameters{};NativeParameterProgram parameterProgram;std::shared_ptr<const NativeParameterCalls> parameterCalls;
 std::array<HeldEventItem,::buffreg::RegistrationSlotCount> events{};NativeEventProgram eventProgram;std::shared_ptr<const NativeEventCalls> eventCalls;
};
// Must build new per-item condition/count/set cache programs for this view.
// Does not enumerate equipment events, run skill calculations or change items.
enum class NativeLevelAttemptCode {Ready,Rejected,NativeFault};
// Rejected means a clean failure; native-fault status retains partial inputs.
using NativeLevelAttemptFactory=std::function<NativeLevelAttemptCode(const inventory::SavedCastEquipment&,NativeLevelAttemptInputs&)>;
enum class NativeLevelReadCode {Ready,RetrySlots,Rejected,NativeFault};
struct NativeLevelReadResult {
 NativeLevelReadCode code=NativeLevelReadCode::Rejected;
 std::array<std::string,::buffreg::RegistrationSlotCount> slotFailures{};
 std::vector<NativeLevelSource> worn,selected;
 std::optional<NativeFeatureLevelInput> feature;
};
using NativeDetailedLevelCollector=std::function<NativeLevelReadResult(const NativeEquipmentAssembly&)>;
struct NativeLevelSlotFailure {Slot slot=Slot::Weapon;unsigned attempt=0;std::string reason;};
struct NativeLevelRetryDiagnostic {unsigned attempts=0;std::vector<NativeLevelSlotFailure> fallbacks;std::string problem;};
enum class NativeBaselineValidationCode {Verified,Rejected,NativeFault};
// Runs only after complete owned worn/selected sources exist, before any events.
using NativeBaselineValidator=std::function<NativeBaselineValidationCode(const PreparationRequest&)>;

enum class NativeLevelRetryCode {Ready,Rejected,WrongThread,Closed,Disabled,AllocationFailed,ProviderFailure,NativeFault};
struct NativeLevelRetryResult {NativeLevelRetryCode code=NativeLevelRetryCode::Rejected;PreparationRequest request;NativeLevelRetryDiagnostic diagnostic;};
struct NativeLevelRetryInspection {std::size_t quarantined=0,active=0;bool disabled=false,closed=false;};
// Owner-thread-only preparation. Unknown unwinds retain the whole attempt;
// caller must keep this object until Stop succeeds. No cast is executed here.
class NativeLevelRetryPreparer {
public:
 NativeLevelRetryPreparer(NativeLevelAttemptFactory,NativeDetailedLevelCollector,NativeBaselineValidator={});
 ~NativeLevelRetryPreparer();
 NativeLevelRetryPreparer(const NativeLevelRetryPreparer&)=delete;
 NativeLevelRetryPreparer& operator=(const NativeLevelRetryPreparer&)=delete;
 NativeLevelRetryResult Prepare(PreparationRequest,inventory::SavedCastEquipment);
 bool Stop()noexcept;bool CanValidateBaseline()const noexcept;NativeLevelRetryInspection Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}

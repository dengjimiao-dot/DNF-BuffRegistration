#pragma once
#include "NativeEquipmentLevelRetry.h"
#include "NativeItemReadPreparation.h"
#include "NativeActorQualificationProgram.h"
namespace buffreg::client {
struct Buff38EquipmentInputContext {
 NativeActorQualificationInput actor;
 std::uintptr_t sourceSkill=0;std::uint64_t revision=0;
 std::array<std::shared_ptr<const NativeEventItemAccess>,::buffreg::RegistrationSlotCount> eventAccess{};
 NativeItemReadSeeds itemCode;NativeActorQualificationSeeds qualificationCode;
 NativeParameterProgram parameterProgram;NativeEventProgram eventProgram;
 std::shared_ptr<const NativeParameterCalls> parameterCalls;
 std::shared_ptr<const NativeEventCalls> eventCalls;
 // Optional genuine source ownership. Without it, the factory creates a scoped
 // native-inventory access descriptor; no empty deleter pretends to hold an item.
 std::array<std::shared_ptr<const void>,::buffreg::RegistrationSlotCount> eventSourceLeases{};
 std::shared_ptr<const void> nativeCodeLease;
 // Observed item/lease and optional native-position snapshots are consumed; mutable caches are rebuilt.
 std::vector<HeldOriginalParameterItem> originalSources;
};
// Concrete native input construction, not an event or skill execution. Creates
// fresh private caches for each reduced view. Partial native faults remain in out
// for NativeLevelRetryPreparer to quarantine; do not discard/replay that attempt.
NativeLevelAttemptCode PrepareBuff38EquipmentInputs(const inventory::SavedCastEquipment&,
 const Buff38EquipmentInputContext&,inventory::NativeCalculationItemPool&,
 inventory::NativeAttributeSnapshotter&,inventory::NativeSetAttributeLookup&,
 NativeQualificationCachePool&,NativeLevelAttemptInputs& out,std::shared_ptr<const void> sourceContext={});
}

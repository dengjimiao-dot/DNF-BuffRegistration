#pragma once
#include "Buff38NativeHost.h"
#include "NativeActorQualificationRead.h"
#include "NativeBuff38CodeSeeds.h"
namespace buffreg::client {
struct NativeBuff38GameSourceServices {
 inventory::NativeFeatureEquipmentReader& equipment;NativeActorQualificationReader& actors;
 inventory::NativeAttributeSnapshotter& attributes;inventory::NativeInstanceSnapshotter& instances;
 std::shared_ptr<const Buff38EquipmentCodeSeeds> code;
 std::shared_ptr<const NativeParameterCalls> parameters;std::shared_ptr<const NativeEventCalls> events;
 std::shared_ptr<NativeSlotCalls> slots;std::shared_ptr<NativeRoleCalls> roles;
 std::shared_ptr<inventory::NativeSource3LevelCollector> source3;
 Buff38NativeDiagnostic diagnostic;
};
// Called only within the original game-thread callback. Keeps independent
// copies of the values and uses the native getters' ordinary short borrows.
class NativeBuff38GameSources {
 NativeBuff38GameSourceServices services_;
public:
 explicit NativeBuff38GameSources(NativeBuff38GameSourceServices);
 bool Read(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,const Buff38HostRole&,Buff38NativeCastInputs&)const;
};
}

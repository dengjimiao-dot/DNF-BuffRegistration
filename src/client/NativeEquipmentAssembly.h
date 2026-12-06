#pragma once
#include "NativeEquipmentParameterConsumer.h"
#include "NativeEquipmentEventConsumer.h"
namespace buffreg::client {
struct NativeEquipmentAssembly {
 inventory::SavedCastEquipment saved;
 EquipmentParameterBinding parameters;
 std::shared_ptr<const NativeEventContext> events;
 bool ready=false;
 EquipmentParameterBinding wornParameters;
};
// Both consumers must use the SAME final physical source view before level construction.
// Parameters may read its owned native calculation representation; events keep the real item.
// Caller supplies actual stable native holds; no ownership is inferred here.
NativeEquipmentAssembly AssembleNativeEquipment(inventory::SavedCastEquipment,
 std::uintptr_t actor,std::uintptr_t sourceSkill,std::uint64_t revision,
 const std::array<HeldParameterItem,::buffreg::RegistrationSlotCount>&,NativeParameterProgram,std::shared_ptr<const NativeParameterCalls>,
 const std::array<HeldEventItem,::buffreg::RegistrationSlotCount>&,NativeEventProgram,std::shared_ptr<const NativeEventCalls>,const std::vector<HeldOriginalParameterItem>& originals={},PreparedActorQualification qualification={});
}

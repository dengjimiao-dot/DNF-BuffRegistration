#pragma once
#include "NativeEquipmentEventConsumer.h"
#include "NativeEquipmentParameterConsumer.h"
#include <functional>
namespace buffreg::client {
// Native getter contract: ordinary item fetched/checked synchronously on the
// admitted event thread. No pointer is leased across the read bar, no destructor
// is delayed, and this API never writes/moves/uses an inventory item.
std::shared_ptr<const NativeEventItemAccess> OpenNativeInventoryEventAccess(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,const ClientEquipmentCandidate&,std::uintptr_t expected,std::shared_ptr<const NativeParameterCalls>,std::function<bool()> current);
}

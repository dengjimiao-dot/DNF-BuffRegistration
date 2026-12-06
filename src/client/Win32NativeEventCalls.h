#pragma once
#include "NativeEquipmentEventConsumer.h"
#include "NativeEquipmentParameterConsumer.h"
#include "NativeBuff38CastRead.h"
namespace buffreg::client {
using NativeSetActivityPreparation=std::function<bool(std::uintptr_t,const std::array<std::uintptr_t,32>&,std::array<unsigned char,32>&)>;
// Native ABI forwarding only. The host provides an original, held enumeration
// bridge and the existing native item validator. No hooks, event replay, item
// acquisition, private probability/material/CD state, or code loading occurs.
std::shared_ptr<const NativeEventCalls> MakeWin32NativeEventCalls(std::uintptr_t originalBridge,
 std::shared_ptr<const void> bridgeLease,std::shared_ptr<const NativeParameterCalls>,
 std::function<void(const char*,unsigned,unsigned)> diagnostic={},NativeSetActivityPreparation activity={});
}

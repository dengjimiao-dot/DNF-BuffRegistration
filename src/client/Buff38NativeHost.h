#pragma once
#include "Buff38Host.h"
#include "NativeBuff38EquipmentInputs.h"
#include "NativeBuff38Baseline.h"
#include "NativeRoleManagerRead.h"
namespace buffreg::client {
// Read-only source descriptors for ONE native cast callback. Their native
// leases/borrow contracts remain explicit; this container creates no such hold.
struct Buff38NativeCastInputs {Buff38EquipmentInputContext equipment;NativeLevelViewInput worn,selected;};
using Buff38NativeInputReader=std::function<bool(std::uintptr_t,std::uintptr_t,std::uint64_t,const Buff38HostRole&,Buff38NativeCastInputs&)>;
using Buff38NativeDiagnostic=std::function<void(const char*,unsigned,unsigned)>;
inline void ReportBuff38Native(const Buff38NativeDiagnostic& report,const char* event,unsigned code,unsigned detail=0)noexcept{try{if(report)report(event,code,detail);}catch(...){}}
// Services and their readers/pools outlive the host and returned requests.
// The native constructor fixes the algorithms; this callback only reads inputs.
struct Buff38NativeHostServices {
 NativeBuff38LevelServices& levels;inventory::NativeCalculationItemPool& items;
 inventory::NativeSetAttributeLookup& sets;NativeQualificationCachePool& qualifiers;
 NativeBuff38IdentityBlock block=nullptr;NativeObservedRebuildReader observed=nullptr;
 Buff38NativeInputReader readInputs;
 Buff38NativeDiagnostic diagnostic;
};
}

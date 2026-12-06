#pragma once
#include "NativeItemReadPreparation.h"
#include "NativeActorQualificationProgram.h"
#include "NativeBuff38CastRead.h"
namespace buffreg::client {
struct Buff38EquipmentCodeSeeds {
 NativeItemReadSeeds item;NativeActorQualificationSeeds actor;
 NativeParameterProgram parameters;NativeEventProgram events;std::vector<unsigned char> levelFinalizer;
 explicit operator bool()const noexcept{return parameters && events && !levelFinalizer.empty() && !item.condition.empty() && !item.count.empty() && !item.sets.empty() && !actor.qualification.empty() && !actor.condition.empty();}
};
enum class Buff38CodeSeedReadCode {Ready,InvalidReader,ReadFailed,ChangedDuringRead,IncompatibleCode,AllocationFailed};
// Before installing any affected hook. Copies original function bytes, validates
// full bodies through existing builders and creates immutable RX programs only.
// Does not construct native objects, execute code, dispatch events or patch code.
Buff38CodeSeedReadCode CaptureNativeBuff38CodeSeeds(NativeBuff38IdentityBlock,Buff38EquipmentCodeSeeds&);
}

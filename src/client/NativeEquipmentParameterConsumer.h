#pragma once
#include "NativeParameterContext.h"
#include "inventory/NativeSetAttributeBank.h"
#include "inventory/SavedCastEquipment.h"
#include "CastScope.h"
#include "inventory/NativeCalculationItem.h"
#include <vector>
#include <optional>
namespace buffreg::client {
struct HeldParameterItem {
 std::uintptr_t item=0,conditionEntry=0;
 std::shared_ptr<const void> itemLease,conditionLease;
 std::uintptr_t setEntry=0;
 std::shared_ptr<const void> setLease;
 std::shared_ptr<const inventory::NativeSetAttributeBank> setAttributes;
 inventory::NativeCalculationItem calculation;bool nativeCallBorrowed=false;
};
// Original provenance for matching/retry, distinct from the owned calculation
// address returned by the parameter getter. Complete provenance is validated
// against the saved captured instance before either consumer can be published.
inline std::uintptr_t ParameterSourceItem(const HeldParameterItem& held)noexcept{
 const auto& c=held.calculation;if(!c.HasMetadata())return held.item;
 return c.address==held.item && c?c.source.item:0;
}
// Calculation-only cache for an actually worn item; never a replacement getter.
struct HeldOriginalParameterItem {
 unsigned nativeSlot=32;ClientEquipmentCandidate observed;HeldParameterItem read;
 // Original numeric positions include clothing outside the saved plan's slots.
 std::optional<inventory::NativeWornItemSnapshot> worn;
};
struct NativeParameterProgram {
 std::uintptr_t enumeration=0,item=0;
 std::shared_ptr<const void> lease;
 explicit operator bool()const noexcept{return enumeration && item && static_cast<bool>(lease);}
};
class NativeParameterCalls {
public:
 virtual ~NativeParameterCalls()=default;
 virtual bool WeaponKind(std::uintptr_t,unsigned&)const noexcept{return false;}
 virtual bool Supported(std::uintptr_t item,const ClientEquipmentCandidate&)const noexcept=0;
 virtual bool SupportedWorn(std::uintptr_t,const inventory::NativeWornItemSnapshot&)const noexcept{return false;}
 virtual std::uintptr_t ItemAt(std::uintptr_t actor,unsigned slot)const=0;
 // Native set-count fallback uses +718; main parameter enumeration uses +A58.
 virtual std::uintptr_t CountItemAt(std::uintptr_t actor,unsigned slot)const=0;
 virtual bool Condition(std::uintptr_t entry,std::uintptr_t item)const=0;
 virtual std::uintptr_t Set(std::uintptr_t entry,std::uintptr_t item)const=0;
 virtual bool OriginalCondition(std::uintptr_t item)const=0;
 virtual std::uintptr_t OriginalAttributes(std::uintptr_t item)const=0;
 virtual std::uintptr_t OriginalSet(std::uintptr_t item)const=0;
 virtual std::uintptr_t OriginalOwner(std::uintptr_t item)const=0;
 // entry==0 explicitly calls the original enumeration bridge, never the hooked entry.
 virtual float Enumeration(std::uintptr_t entry,std::uintptr_t skill,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const=0;
 virtual float Item(std::uintptr_t entry,std::uintptr_t skill,std::uintptr_t item,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const=0;
};
struct ParameterConsumerResult {
 inventory::SavedCastEquipment adjusted;
 EquipmentParameterBinding binding;
 bool ready=false;
};
// Per-slot incomplete inputs are removed BEFORE level preparation. The caller
// must use adjusted, never combine the binding with the old unadjusted rows.
// Registered calculation objects require genuine ownership. Original sources
// may use the explicit native-call borrow; only a fresh original getter result
// selects their cached descriptor. No native ownership is inferred from a pointer.
enum class NativeParameterViewKind {Registered,WornControl};
ParameterConsumerResult BuildNativeEquipmentParameterConsumer(inventory::SavedCastEquipment saved,
 std::uintptr_t actor,std::uintptr_t sourceSkill,std::uint64_t revision,
 const std::array<HeldParameterItem,::buffreg::RegistrationSlotCount>&,NativeParameterProgram,std::shared_ptr<const NativeParameterCalls>,const std::vector<HeldOriginalParameterItem>& originals={},NativeParameterViewKind view=NativeParameterViewKind::Registered);
// Real same-ABI thunks used by the validated native code generator.
std::uintptr_t ParameterMixedGetterAddress()noexcept;
std::uintptr_t ParameterItemConsumerAddress()noexcept;
std::uintptr_t ParameterConditionGetterAddress()noexcept;
std::uintptr_t ParameterAttributeGetterAddress()noexcept;
std::uintptr_t ParameterSetGetterAddress()noexcept;
std::uintptr_t ParameterSetSelectorAddress()noexcept;
// Auxiliary set/condition source reads do not overwrite the enumeration token.
std::uintptr_t ParameterAuxiliaryGetterAddress()noexcept;
std::uintptr_t ParameterAuxiliaryConditionAddress()noexcept;
std::uintptr_t ParameterOwnerGetterAddress()noexcept;
}

namespace buffreg::client {
// Scoped private set read for native level preparation, with no skill publication.
// False means no matching owned cache; do not silently consume an old worn cache.
bool ReadPreparedLevelSet(const EquipmentParameterBinding&,std::uintptr_t actor,std::uintptr_t sourceSkill,std::uint64_t revision,unsigned slot,std::uintptr_t item,std::uintptr_t& result);
}

namespace buffreg::client {
bool ReadPreparedLevelCondition(const EquipmentParameterBinding&,std::uintptr_t actor,std::uintptr_t sourceSkill,std::uint64_t revision,unsigned slot,std::uintptr_t item,bool& result);
}

namespace buffreg::client {
struct PreparedLevelEquipment {
 bool registered=false;std::uintptr_t item=0,observedInstance=0;
 std::shared_ptr<const void> itemLease;
 inventory::NativeAttributeSnapshot attributes;
 inventory::NativeInstanceSnapshot instance;bool nativeCallBorrowed=false;
};
// The exact immutable consumer context is authoritative. No game call, source
// lookup or ownership acquisition occurs in this descriptor query.
bool ReadPreparedLevelEquipment(const EquipmentParameterBinding&,std::uintptr_t actor,std::uintptr_t sourceSkill,
 std::uint64_t revision,unsigned slot,PreparedLevelEquipment&,std::uintptr_t originalItem=0);
}

namespace buffreg::client {
// Read-only identity/ownership audit of mutable condition/set caches. Immutable
// attribute banks and main RX enumeration programs may be shared across views.
bool IndependentPreparedLevelViews(const EquipmentParameterBinding&,const EquipmentParameterBinding&)noexcept;
}

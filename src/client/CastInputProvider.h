#pragma once
#include "core/BuffSupportConfig.h"
#include "NativePreparation.h"
#include "core/CastEquipment.h"
#include <atomic>
namespace buffreg::client {
// Normal host owns this callback for its whole installed lifetime. It reads the
// current saved plan and character equipment at each target cast start, builds a
// CastEquipmentSnapshot, then prepares complete isolated native calculation data.
using CastInputProvider=bool(*)(std::uintptr_t,std::uintptr_t,std::uint64_t,PreparationRequest&);
inline std::atomic<CastInputProvider> castInputProvider{nullptr};
inline void SetCastInputProvider(CastInputProvider provider) noexcept {castInputProvider.store(provider);}
inline bool ReadCastInput(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,PreparationRequest& out) {
    out={};
    const auto read=castInputProvider.load();if (!read) return false;
    PreparationRequest next;
    if (!read(actor,skill,revision,next) || next.actor!=actor || next.sourceSkill!=skill ||
        next.revision!=revision || !next.equipment || !next.equipment->valid ||
        !next.equipment->hasReplacement ||
        (!RegistrationSkillEnabled(next.equipment->skill)) ||
        (!next.equipmentEvents || !next.equipmentParameters.Matches(actor,skill,revision))) return false;
    next.equipment=std::make_shared<const CastEquipmentSnapshot>(*next.equipment);
    out=std::move(next);return true;
}
}

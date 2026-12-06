#pragma once
#include "ClientEquipmentSelection.h"
namespace buffreg {
enum class CastEquipmentSource { Original, Registered };
enum class CastEquipmentFailure { None, NotRegistered, NotFound, Unavailable, ReadFailed };
struct CastEquipmentSlot {
    Slot slot=Slot::Weapon;
    CastEquipmentSource source=CastEquipmentSource::Original;
    CastEquipmentFailure failure=CastEquipmentFailure::NotRegistered;
    std::string reason;
    std::optional<ClientEquipmentCandidate> item;
    ClientEquipmentMatchKind match=ClientEquipmentMatchKind::Missing;
    std::size_t matchingCandidates=0;
};
struct CastEquipmentSnapshot {
    bool valid=false,hasRegistration=false,hasReplacement=false;
    // Diagnostic only. A failed slot must not gate other valid replacements.
    bool allConfiguredFound=false;
    CharacterKey owner;
    SkillKey skill;
    std::uint64_t revision=0;
    std::array<CastEquipmentSlot,::buffreg::RegistrationSlotCount> slots{};
    std::string problem;
};
// Call at cast start using the current character's observations. Detached values
// only: the native consumer must separately validate and hold native objects.
CastEquipmentSnapshot BuildCastEquipment(const RegistrationProfile&,SkillKey,
    const CharacterKey& currentOwner,const std::vector<ClientEquipmentCandidate>& currentItems);
}

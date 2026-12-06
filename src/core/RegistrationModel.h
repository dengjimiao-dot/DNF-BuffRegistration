#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace buffreg {
constexpr std::size_t MaxKeyBytes = 64;
constexpr std::size_t MaxSkillPlans = 3;
constexpr std::size_t RegistrationSlotCount=25;
// Format2 IDs0..14 are stable; new costume entries are appended only.
enum class Slot : std::uint8_t {
    Weapon, Shoulder, Chest, Legs, Waist, Feet, Necklace, Bracelet, Ring,
    Auxiliary, MagicStone, Title, AvatarTop, AvatarBottom, Pet,
    AvatarHat, AvatarHair, AvatarFace, AvatarShoes, AvatarChest, AvatarWaist,
    AvatarSkin, AvatarAura, AvatarWeapon, AvatarAuraSkin
};
constexpr std::array<Slot,::buffreg::RegistrationSlotCount> AllSlots{Slot::Weapon, Slot::Shoulder, Slot::Chest,
    Slot::Legs, Slot::Waist, Slot::Feet, Slot::Necklace, Slot::Bracelet, Slot::Ring,
    Slot::Auxiliary, Slot::MagicStone, Slot::Title, Slot::AvatarTop, Slot::AvatarBottom, Slot::Pet,
    Slot::AvatarHat, Slot::AvatarHair, Slot::AvatarFace, Slot::AvatarShoes,
    Slot::AvatarChest, Slot::AvatarWaist, Slot::AvatarSkin, Slot::AvatarAura,
    Slot::AvatarWeapon, Slot::AvatarAuraSkin};
const char* SlotName(Slot slot) noexcept;
struct CharacterKey {
    std::string realm;
    std::string account;
    std::string character;
    bool operator==(const CharacterKey& other) const noexcept;
};
struct SkillKey {
    std::uint32_t jobId = 0;
    std::uint32_t skillId = 0;
    constexpr bool operator==(const SkillKey& other) const noexcept { return jobId==other.jobId && skillId==other.skillId; }
};
// Local feature selector. This is deliberately not a physical-instance UID.
struct ClientItemSelector {
    std::uint32_t templateId=0;
    std::int32_t qualitySeed=0;
    std::uint32_t preferredList=0;
    std::int32_t preferredPosition=-1;
};
struct SlotBinding { Slot slot = Slot::Weapon; ClientItemSelector item; };
struct SkillPlan { SkillKey skill; std::vector<SlotBinding> bindings; };
struct RegistrationProfile {
    CharacterKey owner;
    std::uint32_t jobId = 0;
    // First specialization; legacy packed awakening values normalize on session load.
    std::uint32_t growType = 0;
    std::uint64_t revision = 0;
    std::vector<SkillPlan> skills;
};
enum class ModelError {
    None, InvalidOwner, InvalidProfession, InvalidSkill, InvalidSlot,
    InvalidItem, TooManySkills, DuplicateSkill, DuplicateSlot
};
struct ModelResult {
    ModelError code = ModelError::None;
    std::string message;
    bool ok() const noexcept { return code == ModelError::None; }
};
ModelResult ValidateSelector(const ClientItemSelector& item);
ModelResult ValidateProfile(const RegistrationProfile& profile);
ModelResult SetBinding(RegistrationProfile& profile, SkillKey skill, Slot slot, ClientItemSelector item);
ModelResult ClearBinding(RegistrationProfile& profile, SkillKey skill, Slot slot);
}

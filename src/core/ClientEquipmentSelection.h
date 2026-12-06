#pragma once
#include "RegistrationModel.h"
#include <optional>
namespace buffreg {
enum class ClientEquipmentPlace { Backpack, Equipped, Outside };
// Detached values from the current character only. The native reader is responsible
// for slot legality, eligibility and role/thread checks. No pointer is retained here.
struct ClientEquipmentCandidate {
    Slot slot=Slot::Weapon;
    std::uint32_t templateId=0;
    std::int32_t qualitySeed=0;
    ClientEquipmentPlace place=ClientEquipmentPlace::Outside;
    std::uint32_t nativeList=0;
    std::int32_t position=-1;
    bool eligible=false;
    bool readSucceeded=true;
};
enum class ClientEquipmentMatchKind { Missing, Quality, TemplateOnly, TemplateFallback };
struct ClientEquipmentSelection {
    ClientEquipmentMatchKind kind=ClientEquipmentMatchKind::Missing;
    std::optional<ClientEquipmentCandidate> item;
    std::size_t matchingCandidates=0;
};
int EquippedPosition(Slot) noexcept;
bool IsAvatarSlot(Slot)noexcept;
struct ClientBackpackRange {unsigned list=0,first=0,last=0;};
std::optional<ClientBackpackRange> RegistrationBackpackRange(Slot)noexcept;
bool ValidClientEquipmentSource(Slot,ClientEquipmentPlace,unsigned list,int position)noexcept;
// Pure selection: no item transactions, process access, cache or UID certification.
ClientEquipmentSelection SelectClientEquipment(Slot,const ClientItemSelector&,
    const std::vector<ClientEquipmentCandidate>&);
}

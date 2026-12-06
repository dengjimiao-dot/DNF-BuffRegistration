#include "ClientEquipmentSelection.h"
#include <algorithm>
#include <tuple>
namespace buffreg {
namespace {
bool Eligible(const ClientEquipmentCandidate& item,Slot slot) {
    return item.readSucceeded && item.eligible && item.templateId && item.slot==slot &&
        ValidClientEquipmentSource(slot,item.place,item.nativeList,item.position);
}
auto Order(const ClientEquipmentCandidate& item,const ClientItemSelector& selector) {
    const bool preferred=item.nativeList==selector.preferredList && item.position==selector.preferredPosition;
    const int priority=item.place==ClientEquipmentPlace::Equipped?0:preferred?1:2;
    return std::make_tuple(priority,item.nativeList,item.position);
}
}
int EquippedPosition(Slot slot) noexcept {
    constexpr std::array<int,RegistrationSlotCount> positions{12,15,14,16,18,17,19,20,21,22,23,13,3,4,25,0,1,2,5,6,7,8,9,10,11};
    const auto index=static_cast<std::size_t>(slot);
    return index<positions.size()?positions[index]:-1;
}
bool IsAvatarSlot(Slot slot)noexcept{const auto position=EquippedPosition(slot);return position>=0 && position<=11;}
std::optional<ClientBackpackRange> RegistrationBackpackRange(Slot slot)noexcept {
    if(EquippedPosition(slot)<0)return std::nullopt;
    if(IsAvatarSlot(slot))return ClientBackpackRange{1,0,209};
    if(slot==Slot::Pet)return ClientBackpackRange{7,0,139};
    return ClientBackpackRange{0,3,64};
}
bool ValidClientEquipmentSource(Slot slot,ClientEquipmentPlace place,unsigned list,int position)noexcept {
    if(position<0 || EquippedPosition(slot)<0)return false;
    if(place==ClientEquipmentPlace::Equipped)return list==3 && position==EquippedPosition(slot);
    const auto range=RegistrationBackpackRange(slot);
    return place==ClientEquipmentPlace::Backpack && range && list==range->list &&
        static_cast<unsigned>(position)>=range->first && static_cast<unsigned>(position)<=range->last;
}
ClientEquipmentSelection SelectClientEquipment(Slot slot,const ClientItemSelector& selector,
    const std::vector<ClientEquipmentCandidate>& candidates) {
    if (!selector.templateId || std::find(AllSlots.begin(),AllSlots.end(),slot)==AllSlots.end()) return {};
    auto search=[&](bool requireSeed) {
        ClientEquipmentSelection result;
        for (const auto& item:candidates) {
            if (!Eligible(item,slot) || item.templateId!=selector.templateId ||
                (requireSeed && item.qualitySeed!=selector.qualitySeed)) continue;
            ++result.matchingCandidates;
            if (!result.item || Order(item,selector)<Order(*result.item,selector)) result.item=item;
        }
        if (result.item) result.kind=requireSeed?ClientEquipmentMatchKind::Quality:
            selector.qualitySeed?ClientEquipmentMatchKind::TemplateFallback:ClientEquipmentMatchKind::TemplateOnly;
        return result;
    };
    if (selector.qualitySeed) {
        auto exact=search(true);
        if (exact.item) return exact;
    }
    return search(false);
}
}

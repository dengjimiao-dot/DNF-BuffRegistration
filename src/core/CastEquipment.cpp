#include "CastEquipment.h"
#include <algorithm>
namespace buffreg {
CastEquipmentSnapshot BuildCastEquipment(const RegistrationProfile& profile,SkillKey skill,
    const CharacterKey& currentOwner,const std::vector<ClientEquipmentCandidate>& items) {
    CastEquipmentSnapshot snapshot;
    const auto valid=ValidateProfile(profile);
    if (!valid.ok()) {snapshot.problem=valid.message;return snapshot;}
    if (!(currentOwner==profile.owner) || skill.jobId!=profile.jobId || !skill.skillId) {
        snapshot.problem="Character or skill does not match the registration.";return snapshot;
    }
    const auto found=std::find_if(profile.skills.begin(),profile.skills.end(),
        [&](const auto& plan){return plan.skill==skill;});
    if (found==profile.skills.end() && !profile.skills.empty()) {
        snapshot.problem="This skill has no registration plan.";return snapshot;
    }
    snapshot.valid=true;snapshot.allConfiguredFound=true;snapshot.owner=currentOwner;
    snapshot.skill=skill;snapshot.revision=profile.revision;
    for (std::size_t index=0;index<AllSlots.size();++index) {
        auto& row=snapshot.slots[index];row.slot=AllSlots[index];
        const SlotBinding* binding=nullptr;
        if (found!=profile.skills.end()) for (const auto& entry:found->bindings)
            if (entry.slot==row.slot) binding=&entry;
        if (binding) {
            snapshot.hasRegistration=true;
            auto selected=SelectClientEquipment(row.slot,binding->item,items);
            row.match=selected.kind;row.matchingCandidates=selected.matchingCandidates;
            row.item=std::move(selected.item);
            if (row.item) {
                row.source=CastEquipmentSource::Registered;row.failure=CastEquipmentFailure::None;
                snapshot.hasReplacement=true;
            } else {
                snapshot.allConfiguredFound=false;row.failure=CastEquipmentFailure::NotFound;
                row.reason="Registered item not found; keep the original native slot read.";
                for (const auto& item:items) {
                    if (item.slot!=row.slot || item.templateId!=binding->item.templateId) continue;
                    if (!item.readSucceeded) {
                        row.failure=CastEquipmentFailure::ReadFailed;
                        row.reason="Registered candidate read failed; keep the original native slot read.";break;
                    }
                    row.failure=CastEquipmentFailure::Unavailable;
                    row.reason="Registered candidate is not usable in this slot; keep the original native slot read.";
                }
            }
        } else {
            row.reason="No registration; keep the original native slot read.";
        }
    }
    return snapshot;
}
}

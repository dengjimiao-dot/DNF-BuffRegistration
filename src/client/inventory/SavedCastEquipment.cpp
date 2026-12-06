#include "SavedCastEquipment.h"
namespace buffreg::client::inventory {
SavedCastEquipment ReadSavedCastEquipment(const RegistrationStore& store,const CharacterKey& owner,SkillKey skill,
    NativeFeatureEquipmentReader& reader,std::uintptr_t actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,NativeAttributeSnapshotter* snapshots,NativeInstanceSnapshotter* instances,const CastEquipmentSnapshot* frozen) {
    SavedCastEquipment result;
    for(std::size_t i=0;i<AllSlots.size();++i)result.reads[i].slot=AllSlots[i];
    if(frozen){result.equipment=*frozen;result.equipment.skill=skill;}else{
    RegistrationProfile profile;result.load=store.Load(owner,profile);
    if(!result.load.ok()){result.equipment.problem=result.load.message;return result;}
    result.equipment=BuildCastEquipment(profile,skill,owner,{});
    if(!result.equipment.valid || !result.equipment.hasRegistration)return result;
    std::vector<ClientEquipmentCandidate> candidates;
    for(const auto& plan:profile.skills) {
        if(!(plan.skill==skill))continue;
        for(const auto& binding:plan.bindings) {
            auto& diagnostic=result.reads[static_cast<std::size_t>(binding.slot)];
            if(!reader.Supports(binding.slot)) {
                ++diagnostic.readFailures;diagnostic.lastFailure=FeatureReadCode::UnsupportedSlot;continue;
            }
            auto observe=[&](unsigned list,unsigned position) {
                ++diagnostic.examined;ClientEquipmentCandidate item;
                const auto code=reader.Read(binding.slot,binding.item.templateId,list,position,actor,roleEpoch,readEpoch,item);
                if(code==FeatureReadCode::Observed || code==FeatureReadCode::Unavailable)candidates.push_back(item);
                else if(code!=FeatureReadCode::NoItem && code!=FeatureReadCode::OtherTemplate && code!=FeatureReadCode::WrongSlot) {
                    ++diagnostic.readFailures;diagnostic.lastFailure=code;
                }
                if(code==FeatureReadCode::StaleContext || code==FeatureReadCode::WrongThread) {
                    result.equipment.valid=false;result.equipment.hasReplacement=false;
                    result.equipment.problem="Character/read context changed; do not enter replacement calculation.";
                    return false;
                }
                return true;
            };
            if(!observe(3,static_cast<unsigned>(EquippedPosition(binding.slot))))return result;
            const auto range=RegistrationBackpackRange(binding.slot);
            if(range)for(unsigned position=range->first;position<=range->last;++position)if(!observe(range->list,position))return result;
        }
    }
    if(!reader.IsCurrent(actor,roleEpoch,readEpoch)) {
        result.equipment.valid=false;result.equipment.hasReplacement=false;
        result.equipment.problem="Character/read context changed before source capture completed.";return result;
    }
    result.equipment=BuildCastEquipment(profile,skill,owner,candidates);
    }
    // Scan and choose features first. Only final choices may evaluate native
    // read-only availability; stateful calculation qualification remains in the
    // original mixed construction order, not in candidate lookup.
    for(auto& row:result.equipment.slots) {
        if(row.source!=CastEquipmentSource::Registered || !row.item)continue;
        auto& diagnostic=result.reads[static_cast<std::size_t>(row.slot)];
        ClientEquipmentCandidate confirmed;
        const auto code=reader.ConfirmSelected(*row.item,actor,roleEpoch,readEpoch,confirmed);
        if(code==FeatureReadCode::Observed){row.item=confirmed;continue;}
        ++diagnostic.readFailures;diagnostic.lastFailure=code;
        if(code==FeatureReadCode::StaleContext || code==FeatureReadCode::WrongThread) {
            result.equipment.valid=false;result.equipment.hasReplacement=false;
            result.equipment.problem="Character/read context changed during selected equipment confirmation.";return result;
        }
        row.source=CastEquipmentSource::Original;row.item.reset();result.equipment.allConfiguredFound=false;
        row.failure=code==FeatureReadCode::Unavailable?CastEquipmentFailure::Unavailable:
            code==FeatureReadCode::NoItem?CastEquipmentFailure::NotFound:CastEquipmentFailure::ReadFailed;
        row.reason="Chosen candidate failed confirmation; retain the original native slot read without evaluating other duplicates.";
    }
    if(snapshots) {
        for(auto& row:result.equipment.slots) {
            if(row.source!=CastEquipmentSource::Registered || !row.item)continue;
            const auto index=static_cast<std::size_t>(row.slot);
            const auto code=reader.SnapshotSelectedAttributes(*row.item,*snapshots,actor,roleEpoch,readEpoch,result.attributes[index],&result.reads[index].attributeCapture);
            if(code==FeatureReadCode::Observed)continue;
            ++result.reads[index].readFailures;result.reads[index].lastFailure=code;
            if(code==FeatureReadCode::StaleContext || code==FeatureReadCode::WrongThread || snapshots->Diagnostic().disabled) {
                result.equipment.valid=false;result.equipment.hasReplacement=false;
                result.equipment.problem="Unsafe attribute capture or changed context; retain original calculation before any events.";return result;
            }
            row.source=CastEquipmentSource::Original;row.item.reset();row.failure=CastEquipmentFailure::ReadFailed;
            row.reason="Registered attribute capture failed; retain original native slot reading.";result.equipment.allConfiguredFound=false;
        }
        result.attributesCaptured=true;
    }
    if(instances) {
        for(auto& row:result.equipment.slots) {
            if(row.source!=CastEquipmentSource::Registered || !row.item)continue;
            const auto index=static_cast<std::size_t>(row.slot);
            const auto code=reader.SnapshotSelectedInstance(*row.item,*instances,actor,roleEpoch,readEpoch,
                result.instances[index],&result.reads[index].instanceCapture,&result.instanceOrigins[index]);
            if(code==FeatureReadCode::Observed)continue;
            ++result.reads[index].readFailures;result.reads[index].lastFailure=code;
            if(code==FeatureReadCode::StaleContext || code==FeatureReadCode::WrongThread || instances->Diagnostic().disabled) {
                result.equipment.valid=false;result.equipment.hasReplacement=false;
                result.equipment.problem="Unsafe instance capture or changed context; retain original calculation before any events.";return result;
            }
            result.attributes[index]={};result.instances[index]={};result.instanceOrigins[index]={};
            row.source=CastEquipmentSource::Original;row.item.reset();row.failure=CastEquipmentFailure::ReadFailed;
            row.reason="Registered instance capture failed; retain original native slot reading.";result.equipment.allConfiguredFound=false;
        }
        result.instancesCaptured=true;
    }
    result.equipment.hasReplacement=false;
    for(const auto& row:result.equipment.slots)if(row.source==CastEquipmentSource::Registered && row.item)
        result.equipment.hasReplacement=true;
    if(!reader.IsCurrent(actor,roleEpoch,readEpoch)) {
        result.equipment.valid=false;result.equipment.hasReplacement=false;
        result.equipment.problem="Character/read context changed after qualification confirmation.";return result;
    }
    for(auto& row:result.equipment.slots) {
        const auto& diagnostic=result.reads[static_cast<std::size_t>(row.slot)];
        if(row.failure!=CastEquipmentFailure::NotFound || !diagnostic.readFailures)continue;
        row.failure=diagnostic.lastFailure==FeatureReadCode::UnsupportedSlot?CastEquipmentFailure::Unavailable:CastEquipmentFailure::ReadFailed;
        row.reason=diagnostic.lastFailure==FeatureReadCode::UnsupportedSlot?
            "Native equipment type not supported by this reader; retain the original native slot read.":
            "Registered item not found and part of the native scan failed; retain the original native slot read.";
    }
    return result;
}
}

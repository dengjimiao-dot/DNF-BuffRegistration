#include "RegistrationModel.h"
#include <algorithm>
#include <set>
#include <utility>
namespace buffreg {
namespace {
bool TextValid(const std::string& s,std::size_t max) {
    return !s.empty() && s.size()<=max && std::none_of(s.begin(),s.end(),[](unsigned char c){return c<32 || c==127;});
}
bool SlotValid(Slot s) { return std::find(AllSlots.begin(),AllSlots.end(),s)!=AllSlots.end(); }
ModelResult Error(ModelError c,const char* message) {return {c,message};}
}
const char* SlotName(Slot s) noexcept {
    constexpr std::array<const char*,::buffreg::RegistrationSlotCount> names{"weapon","shoulder","chest","legs","waist","feet","necklace","bracelet","ring","auxiliary","magic-stone","title","avatar-top","avatar-bottom","pet","avatar-hat","avatar-hair","avatar-face","avatar-shoes","avatar-chest","avatar-waist","avatar-skin","avatar-aura","avatar-weapon","avatar-aura-skin"};
    const auto i=static_cast<std::size_t>(s);return i<names.size()?names[i]:"unsupported";
}
bool CharacterKey::operator==(const CharacterKey& x) const noexcept {return realm==x.realm && account==x.account && character==x.character;}
ModelResult ValidateSelector(const ClientItemSelector& item) {
    if (!item.templateId || item.templateId>0x7fffffffu || item.preferredPosition < -1 || item.preferredList>255)
        return Error(ModelError::InvalidItem,"Invalid client equipment selector.");
    return {};
}
ModelResult ValidateProfile(const RegistrationProfile& p) {
    if(!TextValid(p.owner.realm,MaxKeyBytes)||!TextValid(p.owner.account,MaxKeyBytes)||!TextValid(p.owner.character,MaxKeyBytes))return Error(ModelError::InvalidOwner,"Stable realm, account and character keys are required.");
    if(p.jobId>255 || p.growType==0 || p.growType>255)return Error(ModelError::InvalidProfession,"Invalid profession identity.");
    if(p.skills.size()>MaxSkillPlans)return Error(ModelError::TooManySkills,"Too many skill plans.");
    std::set<std::pair<std::uint32_t,std::uint32_t>> skills;
    for(const auto& plan:p.skills){
        if(plan.skill.jobId!=p.jobId || plan.skill.skillId==0)return Error(ModelError::InvalidSkill,"Skill must belong to the profile job and have a nonzero ID.");
        if(!skills.emplace(plan.skill.jobId,plan.skill.skillId).second)return Error(ModelError::DuplicateSkill,"Duplicate skill registration.");
        std::set<Slot> slots;
        for(const auto& b:plan.bindings){
            if(!SlotValid(b.slot))return Error(ModelError::InvalidSlot,"Unsupported registration slot.");
            if(!slots.insert(b.slot).second)return Error(ModelError::DuplicateSlot,"Each slot may have only one source.");
            const auto& item=b.item;
            const auto validItem=ValidateSelector(item);if(!validItem.ok())return validItem;
        }
    }
    return {};
}
ModelResult SetBinding(RegistrationProfile& p,SkillKey skill,Slot slot,ClientItemSelector item) {
    auto candidate=p;
    auto plan=std::find_if(candidate.skills.begin(),candidate.skills.end(),[&](const auto& s){return s.skill==skill;});
    if(plan==candidate.skills.end()){candidate.skills.push_back({skill,{}});plan=std::prev(candidate.skills.end());}
    auto binding=std::find_if(plan->bindings.begin(),plan->bindings.end(),[&](const auto& b){return b.slot==slot;});
    if(binding==plan->bindings.end())plan->bindings.push_back({slot,std::move(item)});else binding->item=std::move(item);
    auto valid=ValidateProfile(candidate);if(valid.ok())p=std::move(candidate);return valid;
}
ModelResult ClearBinding(RegistrationProfile& p,SkillKey skill,Slot slot) {
    if(!SlotValid(slot))return Error(ModelError::InvalidSlot,"Unsupported registration slot.");
    auto candidate=p;
    for(auto& plan:candidate.skills)if(plan.skill==skill){auto& v=plan.bindings;v.erase(std::remove_if(v.begin(),v.end(),[&](const auto& b){return b.slot==slot;}),v.end());}
    auto valid=ValidateProfile(candidate);if(valid.ok())p=std::move(candidate);return valid;
}
}

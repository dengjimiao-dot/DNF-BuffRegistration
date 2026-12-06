#include "NativeEquipmentParameterConsumer.h"
#include "../core/BuffSupportConfig.h"
#include "EquipmentParameterScope.h"
#include <thread>
#include <stdexcept>
namespace buffreg::client {
namespace {
struct Source {std::uintptr_t item=0,condition=0,setEntry=0;std::shared_ptr<const void> hold,conditionHold,setHold;inventory::NativeAttributeSnapshot attributes;std::shared_ptr<const inventory::NativeSetAttributeBank> sets;bool registered=true;inventory::NativeInstanceOrigin origin;inventory::NativeInstanceSnapshot instance;std::uintptr_t calculationRecord=0;bool nativeCallBorrowed=false;};
struct OriginalSource {unsigned slot=32;Source source;};
class Consumer;
struct Invocation {
 const Consumer* owner=nullptr;Invocation* previous=nullptr;
 unsigned slot=32;std::uintptr_t pending=0;const Source* pendingSource=nullptr;
 std::uintptr_t item=0;const Source* source=nullptr;
 std::uintptr_t auxiliary=0;const Source* auxiliarySource=nullptr;
 std::uintptr_t setItem=0;const Source* setSource=nullptr;
 bool levelRead=false;bool inCondition=false;std::uintptr_t conditionItem=0;const Source* conditionSource=nullptr;
};
thread_local Invocation* invocation=nullptr;
class Consumer final:public NativeParameterContext {
 const std::uintptr_t actor_,source_;const std::uint64_t revision_;const bool castEligible_;
 const std::thread::id owner_=std::this_thread::get_id();
 const std::array<Source,32> sources_;const std::vector<OriginalSource> originals_;const NativeParameterProgram program_;
 const std::shared_ptr<const NativeParameterCalls> calls_;
public:
 Consumer(std::uintptr_t actor,std::uintptr_t source,std::uint64_t revision,std::array<Source,32> sources,
  std::vector<OriginalSource> originals,NativeParameterProgram program,std::shared_ptr<const NativeParameterCalls> calls,bool castEligible):actor_(actor),source_(source),revision_(revision),castEligible_(castEligible),sources_(std::move(sources)),originals_(std::move(originals)),program_(std::move(program)),calls_(std::move(calls)){}
 bool WeaponKind(unsigned& value)const noexcept override{
  const auto* weapon=At(12);return OnOwner() && castEligible_ && weapon && weapon->hold && calls_->WeaponKind(weapon->item,value);
 }
 bool CastEligible()const noexcept override{return castEligible_;}
 bool Matches(std::uintptr_t actor,std::uintptr_t source,std::uint64_t revision)const noexcept override{return owner_==std::this_thread::get_id() && actor==actor_ && source==source_ && revision==revision_;}
 std::uintptr_t Entry()const noexcept override{return program_.enumeration;}
 std::uintptr_t Actor()const noexcept{return actor_;}
 const NativeParameterCalls& Calls()const noexcept{return *calls_;}
 const Source* At(unsigned slot)const noexcept{return slot<sources_.size() && sources_[slot].item?&sources_[slot]:nullptr;}
 bool OnOwner()const noexcept{return owner_==std::this_thread::get_id();}
 const Source* OriginalAt(unsigned slot,std::uintptr_t item)const noexcept{for(const auto& row:originals_)if(row.slot==slot && row.source.item==item)return &row.source;return nullptr;}
 const Source* OriginalAt(unsigned slot)const noexcept{for(const auto& row:originals_)if(row.slot==slot)return &row.source;return nullptr;}
 bool LevelSet(unsigned,std::uintptr_t,std::uintptr_t&)const;
 bool LevelCondition(unsigned,std::uintptr_t,bool&)const;
 bool Independent(const Consumer& other)const{
  if(this==&other || !OnOwner() || !other.OnOwner())return false;
  auto rows=[](const Consumer& c){std::vector<const Source*> r;for(const auto& row:c.sources_)if(row.item)r.push_back(&row);for(const auto& row:c.originals_)r.push_back(&row.source);return r;};
  auto aliases=[](const std::shared_ptr<const void>& a,const std::shared_ptr<const void>& b){return a && b && !a.owner_before(b) && !b.owner_before(a);};
  for(const auto a:rows(*this))for(const auto b:rows(other)){
   const std::uintptr_t ae[]{a->condition,a->setEntry},be[]{b->condition,b->setEntry};
   const std::shared_ptr<const void> ah[]{a->conditionHold,a->setHold},bh[]{b->conditionHold,b->setHold};
   for(unsigned i=0;i<2;++i)for(unsigned j=0;j<2;++j)if(ae[i] && be[j] && (ae[i]==be[j] || aliases(ah[i],bh[j])))return false;
  }
  return true;
 }
 float Enumerate(std::uintptr_t skill,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const override {
  const auto* work=parameters::ForEnumeration(skill,actor);
  if(!castEligible_ || !work || work->equipmentParameters.native.get()!=this)return calls_->Enumeration(0,skill,actor,value,column,job,id,phase);
  Invocation frame;frame.owner=this;frame.previous=invocation;
  float result=0;
  __try{invocation=&frame;result=calls_->Enumeration(program_.enumeration,skill,actor,value,column,job,id,phase);}
  __finally{invocation=frame.previous;}
  return result;
 }
 float Consume(std::uintptr_t skill,std::uintptr_t item,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const {
  auto& frame=*invocation;
  const auto* work=parameters::ForEnumeration(skill,actor);
  if(!work || work->equipmentParameters.native.get()!=this || frame.pending!=item || frame.slot>=32)throw std::runtime_error("Native item consumer missing its enumeration token");
  const auto oldItem=frame.item;const auto* oldSource=frame.source;const auto* chosen=frame.pendingSource;
  frame.slot=32;frame.pending=0;frame.pendingSource=nullptr;
  float result=0;
  __try{frame.item=item;frame.source=chosen;result=calls_->Item(program_.item,skill,item,actor,value,column,job,id,phase);}
  __finally{frame.item=oldItem;frame.source=oldSource;}
  return result;
 }
};
const Consumer& Active(){
 if(invocation && invocation->levelRead && invocation->owner->OnOwner())return *invocation->owner;
 const auto* work=parameters::Current();
 if(!invocation || !work || work->equipmentParameters.native.get()!=invocation->owner)throw std::runtime_error("Prepared native consumer used outside its owned scope");
 return *invocation->owner;
}
std::uintptr_t Get(std::uintptr_t actor,unsigned slot,bool auxiliary){
 const auto& consumer=Active();auto& frame=*invocation;const Source* source=actor==consumer.Actor()?consumer.At(slot):nullptr;
 const auto item=source?source->item:(auxiliary?consumer.Calls().CountItemAt(actor,slot):consumer.Calls().ItemAt(actor,slot));
 const auto* calculation=source?source:consumer.OriginalAt(slot,item);
 if(actor==consumer.Actor()){
  if(auxiliary){frame.auxiliary=item;frame.auxiliarySource=calculation;}
  else{frame.slot=slot;frame.pending=item;frame.pendingSource=calculation;frame.auxiliary=0;frame.auxiliarySource=nullptr;}
 }
 return item;
}
bool Condition(std::uintptr_t item,bool auxiliary){
 const auto& consumer=Active();auto& frame=*invocation;
 const Source* source=auxiliary?(frame.auxiliary==item?frame.auxiliarySource:nullptr):(frame.item==item?frame.source:nullptr);
 const auto before=frame.inCondition;const auto oldItem=frame.conditionItem;const auto* oldSource=frame.conditionSource;bool result=false;
 __try{frame.inCondition=true;frame.conditionItem=item;frame.conditionSource=source;result=source?consumer.Calls().Condition(source->condition,item):consumer.Calls().OriginalCondition(item);}
 __finally{frame.inCondition=before;frame.conditionItem=oldItem;frame.conditionSource=oldSource;}
 return result;
}
void* __fastcall Mixed(void* actor,void*,unsigned slot){return reinterpret_cast<void*>(Get(reinterpret_cast<std::uintptr_t>(actor),slot,false));}
void* __fastcall Auxiliary(void* actor,void*,unsigned slot){return reinterpret_cast<void*>(Get(reinterpret_cast<std::uintptr_t>(actor),slot,true));}
bool __fastcall ItemCondition(void* item,void*){return Condition(reinterpret_cast<std::uintptr_t>(item),false);}
bool __fastcall AuxiliaryCondition(void* item,void*){return Condition(reinterpret_cast<std::uintptr_t>(item),true);}
void* __fastcall Attributes(void* raw,void*){const auto& c=Active();const auto item=reinterpret_cast<std::uintptr_t>(raw);const auto& f=*invocation;return reinterpret_cast<void*>(f.item==item && f.source && f.source->registered?f.source->attributes.address:c.Calls().OriginalAttributes(item));}
std::uintptr_t ReadSet(std::uintptr_t item){
 const auto& c=Active();auto& f=*invocation;if(f.item!=item || !f.source)return c.Calls().OriginalSet(item);
 const auto oldItem=f.setItem;const auto* oldSource=f.setSource;std::uintptr_t result=0;
 __try{f.setItem=item;f.setSource=f.source;result=c.Calls().Set(f.source->setEntry,item);}
 __finally{f.setItem=oldItem;f.setSource=oldSource;}
 return result;
}
bool Consumer::LevelSet(unsigned slot,std::uintptr_t item,std::uintptr_t& result)const{
 result=0;if(!OnOwner())return false;const auto* source=At(slot);if(source && source->item!=item)return false;if(!source)source=OriginalAt(slot,item);if(!source)return false;
 Invocation frame;frame.owner=this;frame.previous=invocation;frame.levelRead=true;frame.item=item;frame.source=source;
 __try{invocation=&frame;result=ReadSet(item);}__finally{invocation=frame.previous;}
 return true;
}
bool Consumer::LevelCondition(unsigned slot,std::uintptr_t item,bool& result)const{
 result=false;if(!OnOwner())return false;const auto* source=At(slot);if(source && source->item!=item)return false;if(!source)source=OriginalAt(slot,item);if(!source)return false;
 Invocation frame;frame.owner=this;frame.previous=invocation;frame.levelRead=true;frame.item=item;frame.source=source;
 __try{invocation=&frame;result=Condition(item,false);}__finally{invocation=frame.previous;}
 return true;
}
void* __fastcall SetAttributes(void* raw,void*){return reinterpret_cast<void*>(ReadSet(reinterpret_cast<std::uintptr_t>(raw)));}
void* __fastcall SelectSet(void* holder,void*,const unsigned* count){
 (void)Active();const auto& f=*invocation;
 if(!f.setSource || f.setItem!=f.item || !count)throw std::runtime_error("Native set selector outside its current item");
 return reinterpret_cast<void*>(f.setSource->sets->Read(reinterpret_cast<std::uintptr_t>(holder),*count));
}
void* __fastcall Owner(void* raw,void*){
 const auto& c=Active();const auto item=reinterpret_cast<std::uintptr_t>(raw);const auto& f=*invocation;
 const bool registered=f.inCondition?(f.conditionItem==item && f.conditionSource && f.conditionSource->registered):(f.item==item && f.source && f.source->registered);
 return reinterpret_cast<void*>(registered?c.Actor():c.Calls().OriginalOwner(item));
}
float __fastcall Consume(void* skill,void*,void* item,void* actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase){
 return Active().Consume(reinterpret_cast<std::uintptr_t>(skill),reinterpret_cast<std::uintptr_t>(item),reinterpret_cast<std::uintptr_t>(actor),value,column,job,id,phase);
}
}
namespace {
bool CapturedSourceMatches(const HeldParameterItem& held,const inventory::SavedCastEquipment& saved,std::size_t index,std::uintptr_t actor){
 const auto& c=held.calculation;const auto& origin=saved.instanceOrigins[index];const auto& captured=saved.instances[index];
 if(!c.HasMetadata())return !saved.instancesCaptured || (captured && origin.item==held.item && origin.record);
 if(!saved.instancesCaptured || !c || c.address!=held.item || c.address>0xfffff02bu || c.actor!=actor || !captured || !c.instance ||
  c.source.item!=origin.item || c.source.record!=origin.record || !c.source.constructionFieldsCaptured || !origin.constructionFieldsCaptured || c.source.infoFlag5c!=origin.infoFlag5c || c.source.supplement!=origin.supplement || c.source.emblemsCaptured!=origin.emblemsCaptured || c.source.emblemIds!=origin.emblemIds || c.instance.address!=captured.address)return false;
 return !c.instance.lease.owner_before(captured.lease) && !captured.lease.owner_before(c.instance.lease);
}
}
ParameterConsumerResult BuildNativeEquipmentParameterConsumer(inventory::SavedCastEquipment saved,
 std::uintptr_t actor,std::uintptr_t source,std::uint64_t revision,const std::array<HeldParameterItem,::buffreg::RegistrationSlotCount>& held,
 NativeParameterProgram program,std::shared_ptr<const NativeParameterCalls> calls,const std::vector<HeldOriginalParameterItem>& originalItems,NativeParameterViewKind view){
 const auto originals=originalItems;
 ParameterConsumerResult result{std::move(saved),{},false};auto& adjusted=result.adjusted;
 if(!actor || !source || !revision || !program || !calls || !adjusted.equipment.valid || !adjusted.attributesCaptured ||
    !RegistrationSkillEnabled(adjusted.equipment.skill))return result;
 if(view!=NativeParameterViewKind::Registered && view!=NativeParameterViewKind::WornControl)return result;
 if(view==NativeParameterViewKind::WornControl)for(const auto& row:adjusted.equipment.slots)if(row.source==CastEquipmentSource::Registered)return result;
 std::array<Source,32> sources{};
 for(std::size_t index=0;index<AllSlots.size();++index){
  auto& row=adjusted.equipment.slots[index];if(row.source!=CastEquipmentSource::Registered)continue;
  const auto slot=EquippedPosition(row.slot);const auto& item=held[index];
  bool sharedMutableState=false;for(const auto& previous:sources)if(previous.item &&
   (previous.item==item.item || previous.condition==item.conditionEntry || previous.setEntry==item.setEntry ||
    previous.condition==item.setEntry || previous.setEntry==item.conditionEntry))sharedMutableState=true;
  const bool complete=!sharedMutableState && row.slot==AllSlots[index] && slot>=0 && slot<32 && row.item && row.item->slot==row.slot && row.item->eligible && row.item->readSucceeded && adjusted.attributes[index] && item.item && item.itemLease &&
   CapturedSourceMatches(item,adjusted,index,actor) &&
   item.conditionEntry>=0x10000 && item.conditionLease && item.setEntry>=0x10000 && item.setLease && item.setAttributes && calls->Supported(item.item,*row.item);
  if(!complete){
   row.source=CastEquipmentSource::Original;row.item.reset();row.failure=CastEquipmentFailure::ReadFailed;
   row.reason=sharedMutableState?"Prepared item/condition/set cache reused by another slot; retain original native read.":
    "Prepared native source/condition/set ownership incomplete; retain this slot's original native read before level construction.";
   adjusted.attributes[index]={};adjusted.instances[index]={};adjusted.instanceOrigins[index]={};adjusted.equipment.allConfiguredFound=false;++adjusted.reads[index].readFailures;adjusted.reads[index].lastFailure=inventory::FeatureReadCode::UnsupportedObject;continue;
  }
  sources[static_cast<unsigned>(slot)]={item.item,item.conditionEntry,item.setEntry,item.calculation?item.calculation.lease:item.itemLease,item.conditionLease,item.setLease,adjusted.attributes[index],item.setAttributes};
  if(item.calculation)sources[static_cast<unsigned>(slot)].calculationRecord=item.item+0xfd0;
  if(adjusted.instancesCaptured){sources[static_cast<unsigned>(slot)].origin=adjusted.instanceOrigins[index];sources[static_cast<unsigned>(slot)].instance=adjusted.instances[index];}
 }
 adjusted.equipment.hasReplacement=false;for(const auto& row:adjusted.equipment.slots)if(row.source==CastEquipmentSource::Registered)adjusted.equipment.hasReplacement=true;
 if(!adjusted.equipment.hasReplacement && view!=NativeParameterViewKind::WornControl)return result;
 std::vector<OriginalSource> preserved;
 for(const auto& row:originals){
  if(row.nativeSlot>=32){adjusted.equipment.problem="Preserved worn cache has an invalid native slot.";return result;}
  if(sources[row.nativeSlot].item)continue;
  const auto& item=row.read;const auto& observed=row.observed;
  const bool supported=row.worn?
   (row.worn->position==row.nativeSlot && row.worn->origin.item==item.item && row.worn->origin.record==item.item+0xfd0 && row.worn->attributes && row.worn->instance && calls->SupportedWorn(item.item,*row.worn)):
   (observed.readSucceeded && observed.eligible && observed.place==ClientEquipmentPlace::Equipped && observed.nativeList==3 && observed.position==static_cast<int>(row.nativeSlot) && EquippedPosition(observed.slot)==static_cast<int>(row.nativeSlot) && calls->Supported(item.item,observed));
  if(item.calculation.HasMetadata() || !supported || !item.item || (!item.itemLease && !item.nativeCallBorrowed) || item.conditionEntry<0x10000 || !item.conditionLease || item.setEntry<0x10000 || !item.setLease || !item.setAttributes){adjusted.equipment.problem="Preserved worn cache ownership or qualification is incomplete.";return result;}
  auto aliases=[&](const Source& before){return before.item && (before.item==item.item || before.condition==item.conditionEntry || before.setEntry==item.setEntry || before.condition==item.setEntry || before.setEntry==item.conditionEntry);};
  for(const auto& before:sources)if(aliases(before)){adjusted.equipment.problem="Preserved worn cache aliases another native cache.";return result;}
  for(const auto& before:preserved)if(aliases(before.source)){adjusted.equipment.problem="Preserved worn cache aliases another native cache.";return result;}
  Source chosen{item.item,item.conditionEntry,item.setEntry,item.itemLease,item.conditionLease,item.setLease,{},item.setAttributes,false};
  chosen.nativeCallBorrowed=item.nativeCallBorrowed;
  if(row.worn){chosen.attributes=row.worn->attributes;chosen.instance=row.worn->instance;chosen.origin=row.worn->origin;}
  preserved.push_back({row.nativeSlot,std::move(chosen)});
 }
 auto context=std::make_shared<const Consumer>(actor,source,revision,std::move(sources),std::move(preserved),std::move(program),std::move(calls),view==NativeParameterViewKind::Registered);
 result.binding={actor,source,context->Entry(),revision,context,context};result.ready=true;return result;
}
bool ReadPreparedLevelSet(const EquipmentParameterBinding& binding,std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,unsigned slot,std::uintptr_t item,std::uintptr_t& result){
 result=0;if(!binding.Matches(actor,skill,revision) || slot>=32 || !item)return false;
 const auto owned=std::dynamic_pointer_cast<const Consumer>(binding.native);return owned && owned->LevelSet(slot,item,result);
}
bool ReadPreparedLevelCondition(const EquipmentParameterBinding& binding,std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,unsigned slot,std::uintptr_t item,bool& result){
 result=false;if(!binding.Matches(actor,skill,revision) || slot>=32 || !item)return false;
 const auto owned=std::dynamic_pointer_cast<const Consumer>(binding.native);return owned && owned->LevelCondition(slot,item,result);
}
std::uintptr_t ParameterMixedGetterAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&Mixed);}
std::uintptr_t ParameterItemConsumerAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&Consume);}
std::uintptr_t ParameterConditionGetterAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&ItemCondition);}
std::uintptr_t ParameterAttributeGetterAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&Attributes);}
std::uintptr_t ParameterSetGetterAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&SetAttributes);}
std::uintptr_t ParameterSetSelectorAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&SelectSet);}
std::uintptr_t ParameterAuxiliaryGetterAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&Auxiliary);}
std::uintptr_t ParameterAuxiliaryConditionAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&AuxiliaryCondition);}
std::uintptr_t ParameterOwnerGetterAddress()noexcept{return reinterpret_cast<std::uintptr_t>(&Owner);}
}

namespace buffreg::client {
bool ReadPreparedLevelEquipment(const EquipmentParameterBinding& binding,std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,unsigned slot,PreparedLevelEquipment& output,std::uintptr_t originalItem){
 output={};if(slot>=32 || !binding.Matches(actor,skill,revision))return false;
 const auto context=std::dynamic_pointer_cast<const Consumer>(binding.native);if(!context)return false;
 const auto registered=context->At(slot);const auto source=registered?registered:(originalItem?context->OriginalAt(slot,originalItem):context->OriginalAt(slot));if(!source || (!registered && (!source->attributes || !source->instance)))return true;
 output={source->registered,source->item,source->calculationRecord?source->calculationRecord:source->origin.record,source->hold,source->attributes,source->instance,source->nativeCallBorrowed};return true;
}
}

namespace buffreg::client {
bool IndependentPreparedLevelViews(const EquipmentParameterBinding& first,const EquipmentParameterBinding& second)noexcept{
 try{
  if(!first.Matches(first.actor,first.sourceSkill,first.revision) || !second.Matches(first.actor,first.sourceSkill,first.revision))return false;
  const auto a=std::dynamic_pointer_cast<const Consumer>(first.native),b=std::dynamic_pointer_cast<const Consumer>(second.native);
  return a && b && a->Independent(*b);
 }catch(...){return false;}
}
}

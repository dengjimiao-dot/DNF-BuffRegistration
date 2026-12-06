#include "../core/BuffSupportConfig.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeEquipmentLevelRetry.h"
#include <atomic>
#include <thread>
#include <new>
#include "NativeEquipmentLevelPreparation.h"
#include <exception>
namespace buffreg::client {
bool BuildAssembledPreparationRequest(PreparationRequest baseline,NativeEquipmentAssembly assembly,
 const NativeFinalLevelCollector& collect,PreparationRequest& output,std::string* diagnostic){
 output={};if(diagnostic)diagnostic->clear();
 auto reject=[&](const char* message){if(diagnostic)*diagnostic=message;return false;};
 if(!assembly.ready || !assembly.events || !assembly.saved.equipment.valid || !assembly.saved.equipment.hasReplacement)
  return reject("No jointly prepared registered equipment remains.");
 if(!assembly.parameters.Matches(baseline.actor,baseline.sourceSkill,baseline.revision))
  return reject("Prepared equipment does not belong to this actor, skill, revision or thread.");
 if(!baseline.baselineCertified || !baseline.preEquipmentEffectiveLevel || !baseline.classInfo || !baseline.learnedLevel)
  return reject("Native non-equipment baseline is incomplete or untrusted.");
 if(!collect)return reject("No native final-view level collector is available.");
 baseline.wornLevelSources.clear();baseline.selectedLevelSources.clear();baseline.attributes.clear();
 for(std::size_t i=0;i<AllSlots.size();++i)if(assembly.saved.equipment.slots[i].source==CastEquipmentSource::Registered){
  if(!assembly.saved.attributes[i])return reject("A final registered source has no owned native attribute snapshot.");
  baseline.attributes.push_back(assembly.saved.attributes[i]);
 }
 // The callback sees the WHOLE final mixed view. Its native set/extra-source
 // selection must use this view; copying old selected-level vectors is invalid.
 try{if(!collect(assembly.saved,baseline.wornLevelSources,baseline.selectedLevelSources))return reject("Native level-source collection rejected the final mixed equipment view.");}
 catch(const std::exception&){return reject("Native level-source collection raised a C++ failure.");}
 catch(...){return reject("Native level-source collection failed.");}
 baseline.equipment=std::make_shared<const CastEquipmentSnapshot>(assembly.saved.equipment);
 baseline.equipmentParameters=std::move(assembly.parameters);baseline.equipmentEvents=std::move(assembly.events);
 output=std::move(baseline);return true;
}

struct NativeLevelRetryPreparer::State {
 struct Frame {
  PreparationRequest baseline;inventory::SavedCastEquipment current;
  NativeLevelAttemptFactory factory;NativeDetailedLevelCollector collect;NativeBaselineValidator validate;
  NativeLevelAttemptInputs inputs;std::vector<NativeLevelAttemptInputs> history;
  NativeEquipmentAssembly assembly;NativeLevelReadResult read;
  std::array<std::uintptr_t,::buffreg::RegistrationSlotCount> frozenItems{};NativeLevelRetryResult result;
  Frame* next=nullptr;
  void Reject(const char* reason){result.code=NativeLevelRetryCode::Rejected;result.request={};result.diagnostic.problem=reason;}
  void Fallback(std::size_t i,const std::string& reason){
   auto& row=current.equipment.slots[i];row.source=CastEquipmentSource::Original;row.item.reset();row.failure=CastEquipmentFailure::ReadFailed;row.reason=reason;
   current.attributes[i]={};current.instances[i]={};current.instanceOrigins[i]={};++current.reads[i].readFailures;current.reads[i].lastFailure=inventory::FeatureReadCode::UnsupportedObject;current.equipment.allConfiguredFound=false;
   result.diagnostic.fallbacks.push_back({AllSlots[i],result.diagnostic.attempts,reason});
  }
  bool AnyRegistered(){current.equipment.hasReplacement=false;for(const auto& row:current.equipment.slots)if(row.source==CastEquipmentSource::Registered)current.equipment.hasReplacement=true;return current.equipment.hasReplacement;}
 };
 const std::thread::id owner=std::this_thread::get_id();NativeLevelAttemptFactory factory;NativeDetailedLevelCollector collect;NativeBaselineValidator validate;
 Frame* quarantine=nullptr;std::atomic<std::size_t> count{0},active{0};std::atomic<bool> disabled{false},closed{false};
 State(NativeLevelAttemptFactory f,NativeDetailedLevelCollector c,NativeBaselineValidator v):factory(std::move(f)),collect(std::move(c)),validate(std::move(v)){if(!factory || !collect)disabled=true;}
 bool OnOwner()const noexcept{return owner==std::this_thread::get_id();}
 static bool SameOwner(const std::shared_ptr<const void>& a,const std::shared_ptr<const void>& b){return a && b && !a.owner_before(b) && !b.owner_before(a);}
 struct Cache {std::uintptr_t entry=0;std::shared_ptr<const void> owner;};
 static std::array<Cache,4> Caches(const NativeLevelAttemptInputs& in,std::size_t i){return {{{in.parameters[i].conditionEntry,in.parameters[i].conditionLease},{in.parameters[i].setEntry,in.parameters[i].setLease},{in.events[i].countEntry,in.events[i].countLease},{in.events[i].itemCondition,in.events[i].itemConditionLease}}};}
 static std::vector<Cache> EveryCache(const NativeLevelAttemptInputs& input){
  std::vector<Cache> values;if(input.qualification.entry)values.push_back({input.qualification.entry,input.qualification.lease});for(std::size_t i=0;i<AllSlots.size();++i)for(const auto& v:Caches(input,i))values.push_back(v);
  for(const auto& row:input.originalParameters){values.push_back({row.read.conditionEntry,row.read.conditionLease});values.push_back({row.read.setEntry,row.read.setLease});}return values;
 }
 static bool Fresh(const Frame& f){
  std::vector<Cache> used;if(f.inputs.qualification.entry)used.push_back({f.inputs.qualification.entry,f.inputs.qualification.lease});
  for(std::size_t i=0;i<AllSlots.size();++i)if(f.current.equipment.slots[i].source==CastEquipmentSource::Registered)for(const auto& v:Caches(f.inputs,i))used.push_back(v);
  for(const auto& row:f.inputs.originalParameters){bool replaced=false;for(const auto& slot:f.current.equipment.slots)if(slot.source==CastEquipmentSource::Registered && EquippedPosition(slot.slot)==static_cast<int>(row.nativeSlot))replaced=true;
   if(!replaced){used.push_back({row.read.conditionEntry,row.read.conditionLease});used.push_back({row.read.setEntry,row.read.setLease});}}
  for(const auto& past:f.history){const auto previous=EveryCache(past);for(const auto& now:used)if(now.entry && now.owner)for(const auto& old:previous)if(old.entry && old.owner && (old.entry==now.entry || SameOwner(old.owner,now.owner)))return false;}
  return true;
 }
 static bool Sources(const std::vector<NativeLevelSource>& rows){
  unsigned finalizers=0;
  for(std::size_t i=0;i<rows.size();++i){const auto& row=rows[i];if(!row.address || !row.lease)return false;
   if(row.kind==NativeLevelSourceKind::Finalizer){if(++finalizers!=1 || i+1!=rows.size())return false;}
   else if(row.kind!=NativeLevelSourceKind::Attribute && row.kind!=NativeLevelSourceKind::RowList)return false;
  }
  return finalizers==1;
 }
 static void Run(Frame& f){
  if((!f.baseline.baselineCertified && !f.validate) || !f.baseline.preEquipmentEffectiveLevel || !f.baseline.classInfo || !f.baseline.learnedLevel || f.baseline.actor<0x10000 || f.baseline.sourceSkill<0x10000 || !f.baseline.revision ||
   !f.current.equipment.valid || !f.current.attributesCaptured || !RegistrationSkillEnabled(f.current.equipment.skill) || !f.AnyRegistered()){f.Reject("Native level preparation requires a trusted baseline and registered Buff38 inputs.");return;}
  for(unsigned pass=0;pass<=AllSlots.size();++pass){
   f.result.diagnostic.attempts=pass+1;f.inputs={};f.assembly={};f.read={};
   const auto inputCode=f.factory(f.current,f.inputs);
   if(inputCode==NativeLevelAttemptCode::NativeFault){f.result.code=NativeLevelRetryCode::NativeFault;f.result.diagnostic.problem="Native input preparation fault; retain partial inputs and prior attempts.";return;}
   if(inputCode!=NativeLevelAttemptCode::Ready){f.Reject("Fresh native preparation input factory rejected the view.");return;}
   if(!Fresh(f)){f.Reject("A mutable native cache entry or cache owner was reused after level collection.");return;}
   // Keep every attempt, so addresses cannot silently recycle while collecting
   // a reduced view, and every native input survives an unknown unwind.
   f.history.push_back(f.inputs);
   bool sourceChanged=false;
   for(std::size_t i=0;i<AllSlots.size();++i)if(f.current.equipment.slots[i].source==CastEquipmentSource::Registered && f.frozenItems[i]){
    const auto p=ParameterSourceItem(f.inputs.parameters[i]),e=f.inputs.events[i].item;
    if((p && p!=f.frozenItems[i]) || (e && e!=f.frozenItems[i])){f.Fallback(i,"Native registered item changed during preparation; preserve this slot's original read.");sourceChanged=true;}
   }
   if(sourceChanged){if(!f.AnyRegistered()){f.Reject("No registered native source remains after source changes.");return;}continue;}
   f.assembly=AssembleNativeEquipment(f.current,f.baseline.actor,f.baseline.sourceSkill,f.baseline.revision,f.inputs.parameters,f.inputs.parameterProgram,f.inputs.parameterCalls,f.inputs.events,f.inputs.eventProgram,f.inputs.eventCalls,f.inputs.originalParameters,f.inputs.qualification);
   for(std::size_t i=0;i<AllSlots.size();++i)if(f.current.equipment.slots[i].source==CastEquipmentSource::Registered && f.assembly.saved.equipment.slots[i].source==CastEquipmentSource::Original)
    f.result.diagnostic.fallbacks.push_back({AllSlots[i],f.result.diagnostic.attempts,f.assembly.saved.equipment.slots[i].reason});
   if(!f.assembly.ready){f.current=f.assembly.saved;f.Reject(f.current.equipment.problem.empty()?"Joint native parameter/event preparation has no safe registered view.":f.current.equipment.problem.c_str());return;}
   f.assembly.wornParameters=f.inputs.wornParameters;
   if(f.assembly.wornParameters.native && (!f.assembly.wornParameters.Matches(f.baseline.actor,f.baseline.sourceSkill,f.baseline.revision) ||
    f.assembly.wornParameters.native->CastEligible() || !IndependentPreparedLevelViews(f.assembly.wornParameters,f.assembly.parameters))){f.Reject("Actual worn and selected native cache contexts do not match this preparation.");return;}
   f.current=f.assembly.saved;
   for(std::size_t i=0;i<AllSlots.size();++i)if(f.current.equipment.slots[i].source==CastEquipmentSource::Registered && !f.frozenItems[i])f.frozenItems[i]=ParameterSourceItem(f.inputs.parameters[i]);
   f.read=f.collect(f.assembly);
   if(f.read.code==NativeLevelReadCode::NativeFault){f.result.code=NativeLevelRetryCode::NativeFault;f.result.diagnostic.problem="Native level collection fault; retain the entire preparation invocation.";return;}
   if(f.read.code==NativeLevelReadCode::Rejected){f.Reject("Native level collection rejected the complete view.");return;}
   bool failures=false;for(const auto& reason:f.read.slotFailures)if(!reason.empty())failures=true;
   if(f.read.code==NativeLevelReadCode::Ready){
    if(failures || !Sources(f.read.worn) || !Sources(f.read.selected)){f.Reject("Native level collection returned incomplete, unowned or contradictory sources.");return;}
    auto baseline=f.baseline;
    if(baseline.feature!=f.read.feature){f.Reject("Native feature level view does not match the captured dependency.");return;}
    if(baseline.feature)baseline.feature=std::move(f.read.feature);
    if(!baseline.baselineCertified){
     baseline.wornLevelSources=f.read.worn;baseline.selectedLevelSources=f.read.selected;
     const auto proof=f.validate(baseline);
     if(proof==NativeBaselineValidationCode::NativeFault){f.result.code=NativeLevelRetryCode::NativeFault;f.result.diagnostic.problem="Native baseline verification fault; retain complete preparation.";return;}
     if(proof!=NativeBaselineValidationCode::Verified){f.Reject("Native baseline control replay did not match the current original skill.");return;}
     baseline.baselineCertified=true;
    }
    NativeFinalLevelCollector collected=[&](const auto&,auto& worn,auto& selected){worn=std::move(f.read.worn);selected=std::move(f.read.selected);return true;};
    if(!BuildAssembledPreparationRequest(std::move(baseline),f.assembly,collected,f.result.request,&f.result.diagnostic.problem)){f.result.code=NativeLevelRetryCode::Rejected;return;}
    f.result.code=NativeLevelRetryCode::Ready;return;
   }
   if(f.read.code!=NativeLevelReadCode::RetrySlots || !failures){f.Reject("Native level retry did not identify a registered slot to remove.");return;}
   for(std::size_t i=0;i<AllSlots.size();++i)if(!f.read.slotFailures[i].empty() && f.current.equipment.slots[i].source!=CastEquipmentSource::Registered){f.Reject("Native level retry reported an original source; it cannot be replaced safely.");return;}
   for(std::size_t i=0;i<AllSlots.size();++i)if(!f.read.slotFailures[i].empty())f.Fallback(i,f.read.slotFailures[i]);
   if(!f.AnyRegistered()){f.Reject("Every registered level source fell back before calculation.");return;}
  }
  f.Reject("Native level preparation exceeded its monotone slot-removal bound.");
 }
 enum class CallCode {Returned,CppFailure,NativeFault};
 static CallCode InvokeCpp(Frame* f){try{Run(*f);return CallCode::Returned;}catch(...){return CallCode::CppFailure;}}
 static CallCode Invoke(Frame* f)noexcept{__try{return InvokeCpp(f);}__except(EXCEPTION_EXECUTE_HANDLER){return CallCode::NativeFault;}}
 void Quarantine(std::unique_ptr<Frame>& f)noexcept{disabled=true;f->next=quarantine;quarantine=f.release();++count;}
};
NativeLevelRetryPreparer::NativeLevelRetryPreparer(NativeLevelAttemptFactory factory,NativeDetailedLevelCollector collect,NativeBaselineValidator validate):state_(std::make_unique<State>(std::move(factory),std::move(collect),std::move(validate))){}
NativeLevelRetryPreparer::~NativeLevelRetryPreparer(){Stop();}
NativeLevelRetryResult NativeLevelRetryPreparer::Prepare(PreparationRequest baseline,inventory::SavedCastEquipment saved){
 auto& s=*state_;if(!s.OnOwner())return {NativeLevelRetryCode::WrongThread};if(s.closed)return {NativeLevelRetryCode::Closed};if(s.disabled)return {NativeLevelRetryCode::Disabled};
 struct Active {std::atomic<std::size_t>& value;explicit Active(std::atomic<std::size_t>& v):value(v){++value;}~Active(){--value;}} active(s.active);
 auto frame=std::unique_ptr<State::Frame>(new(std::nothrow) State::Frame);if(!frame)return {NativeLevelRetryCode::AllocationFailed};
 frame->baseline=std::move(baseline);frame->current=std::move(saved);
 try{frame->factory=s.factory;frame->collect=s.collect;frame->validate=s.validate;}catch(const std::bad_alloc&){return {NativeLevelRetryCode::AllocationFailed};}catch(...){return {NativeLevelRetryCode::ProviderFailure};}
 const auto call=State::Invoke(frame.get());
 if(call!=State::CallCode::Returned || frame->result.code==NativeLevelRetryCode::NativeFault){
  auto code=call==State::CallCode::CppFailure?NativeLevelRetryCode::ProviderFailure:NativeLevelRetryCode::NativeFault;
  auto diagnostic=std::move(frame->result.diagnostic);s.Quarantine(frame);
  try{if(diagnostic.problem.empty())diagnostic.problem=call==State::CallCode::CppFailure?"Native preparation provider raised an unknown C++ failure; invocation retained.":"Native preparation raised a native fault; invocation retained.";}catch(...){}
  return {code,{},std::move(diagnostic)};
 }
 return std::move(frame->result);
}
bool NativeLevelRetryPreparer::Stop()noexcept{auto& s=*state_;if(!s.OnOwner() || s.disabled || s.active.load() || s.count.load())return false;s.closed=true;s.factory={};s.collect={};s.validate={};return true;}
bool NativeLevelRetryPreparer::CanValidateBaseline()const noexcept{const auto& s=*state_;return s.OnOwner() && !s.closed && !s.disabled && static_cast<bool>(s.validate);}
NativeLevelRetryInspection NativeLevelRetryPreparer::Diagnostic()const noexcept{const auto& s=*state_;return {s.count.load(),s.active.load(),s.disabled.load(),s.closed.load()};}
}

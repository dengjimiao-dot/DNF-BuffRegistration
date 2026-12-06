#include "../core/BuffSupportConfig.h"
#include "NativeBuff38EquipmentInputs.h"
#include "NativeEventItemAccess.h"
#include <new>
namespace buffreg::client {
namespace {
bool Current(const NativeActorQualificationInput& actor)noexcept{try{return actor.current && actor.current();}catch(...){return false;}}
bool Unsafe(inventory::NativeCalculationItemPool& items,inventory::NativeAttributeSnapshotter& attributes,NativeQualificationCachePool& qualifiers)noexcept{
 return items.Diagnostic().disabled || attributes.Diagnostic().disabled || qualifiers.Diagnostic().disabled;
}
NativeLevelAttemptCode PrepareOriginals(const Buff38EquipmentInputContext& context,inventory::NativeCalculationItemPool& items,
 inventory::NativeAttributeSnapshotter& attributes,inventory::NativeSetAttributeLookup& lookup,NativeQualificationCachePool& qualifiers,
 std::vector<HeldOriginalParameterItem>& originals){
 using Code=NativeLevelAttemptCode;const auto& actor=context.actor;
  for(const auto& observed:context.originalSources){
   // Prepare worn caches even for configured slots: joint assembly can drop a
   // failed registration later, and its preserved native getter still needs
   // the same final-view count/condition inputs without retrying an event.
   if(!Current(actor))return Code::Rejected;
   NativeItemReadInput read{observed.observed,observed.read.item,actor.actor,observed.read.itemLease,actor.actorLease,actor.current};read.worn=observed.worn;read.nativeCallBorrowed=actor.nativeCallBorrowed;
   auto prepared=PrepareNativeItemRead(read,context.itemCode,*actor.generation,*context.parameterCalls,lookup,attributes);
   if(Unsafe(items,attributes,qualifiers))return Code::NativeFault;
   if(prepared.code!=NativeItemPrepareCode::Ready)return Code::Rejected;
   originals.push_back({observed.nativeSlot,observed.observed,std::move(prepared.item),observed.worn});
  }
 return Current(actor)?Code::Ready:Code::Rejected;
}
}
NativeLevelAttemptCode PrepareBuff38EquipmentInputs(const inventory::SavedCastEquipment& supplied,
 const Buff38EquipmentInputContext& provided,inventory::NativeCalculationItemPool& items,
 inventory::NativeAttributeSnapshotter& attributes,inventory::NativeSetAttributeLookup& lookup,
 NativeQualificationCachePool& qualifiers,NativeLevelAttemptInputs& out,std::shared_ptr<const void> sourceContext){
 using Code=NativeLevelAttemptCode;out={};out.sourceContext=std::move(sourceContext);
 try{
  const auto saved=supplied;const auto context=provided;const auto& actor=context.actor;
  if(context.sourceSkill<0x10000 || !context.revision || actor.actor<0x10000 || (!actor.actorLease && !actor.nativeCallBorrowed) || actor.phase!=NativeQualificationPhase::EventExecution || !actor.generation || !actor.flag || !Current(actor) ||
   !context.parameterProgram || !context.eventProgram || !context.parameterCalls || !context.eventCalls || !context.nativeCodeLease ||
   !saved.equipment.valid || !saved.equipment.hasReplacement || !saved.attributesCaptured || !saved.instancesCaptured || !RegistrationSkillEnabled(saved.equipment.skill))return Code::Rejected;
  if(Unsafe(items,attributes,qualifiers))return Code::NativeFault;
  out.parameterProgram=context.parameterProgram;out.eventProgram=context.eventProgram;out.parameterCalls=context.parameterCalls;out.eventCalls=context.eventCalls;
  const auto qualification=BuildNativeActorQualificationProgram(actor,context.qualificationCode,qualifiers);
  if(qualification.code==NativeActorQualificationProgramCode::NativeFault || Unsafe(items,attributes,qualifiers))return Code::NativeFault;
  if(!qualification.program || !qualification.program.binding.nativeActorState)return Code::Rejected;
  out.qualification=qualification.program.binding;
  for(std::size_t i=0;i<AllSlots.size();++i){
   const auto& row=saved.equipment.slots[i];if(row.source!=CastEquipmentSource::Registered)continue;
   if(!Current(actor))return Code::Rejected;
   const auto& origin=saved.instanceOrigins[i];
   if(row.slot!=AllSlots[i] || !row.item || !saved.attributes[i] || !saved.instances[i] || !origin.constructionFieldsCaptured)continue;
   auto access=context.eventAccess[i];
   if(!access && !context.eventSourceLeases[i] && context.sourceSkill && context.revision)access=OpenNativeInventoryEventAccess(actor.actor,context.sourceSkill,context.revision,*row.item,origin.item,context.parameterCalls,actor.eventCurrent?actor.eventCurrent:actor.current);
   if(access){if(!access->Matches(actor.actor,context.sourceSkill,context.revision,*row.item,origin.item))continue;}
   else if(!context.eventSourceLeases[i] || !context.parameterCalls->Supported(origin.item,*row.item) || !context.eventCalls->Supported(origin.item,*row.item))continue;
   // A scoped access descriptor performs no real-item read during preparation.
   // Its actual native lookup/validation occurs only in the admitted event frame.
   inventory::NativeCalculationItemInput input;input.selected=*row.item;input.instance=saved.instances[i];input.source=origin;input.actor=actor.actor;input.actorLease=actor.actorLease;input.nativeCallBorrowed=actor.nativeCallBorrowed;
   auto captured=items.Capture(input);
   if(captured.code==inventory::AttributeCaptureCode::NativeFault || Unsafe(items,attributes,qualifiers))return Code::NativeFault;
   if(!captured.item)continue;
   // Publish ownership to the attempt before any further native lookup. It is
   // retained even if a later unknown native unwind requires quarantine.
   auto& parameter=out.parameters[i];parameter.item=captured.item.address;parameter.itemLease=captured.item.lease;parameter.calculation=captured.item;
   NativeItemReadInput read{*row.item,captured.item.address,actor.actor,captured.item.lease,actor.actorLease,actor.current};read.nativeCallBorrowed=actor.nativeCallBorrowed;
   auto prepared=PrepareNativeItemRead(read,context.itemCode,*actor.generation,*context.parameterCalls,lookup,attributes);
   if(Unsafe(items,attributes,qualifiers))return Code::NativeFault;
   if(prepared.code!=NativeItemPrepareCode::Ready){parameter={};continue;}
   prepared.item.calculation=captured.item;parameter=std::move(prepared.item);
   auto eventRead=BuildWin32NativeEventItemReadProgram(context.itemCode.condition,context.itemCode.count,static_cast<unsigned>(actor.actor),*actor.generation);
   if(!eventRead){parameter={};continue;}
   if(!Current(actor))return Code::Rejected;
   // The held-source check or scoped lookup validates original +238. Body uses the
   // REAL item so probability, material, cooldown and counters remain native.
   out.events[i]={origin.item,out.qualification.entry,0x16d09f0,context.eventSourceLeases[i],out.qualification.lease,context.nativeCodeLease,eventRead.count,eventRead.condition,eventRead.lease,eventRead.lease};
   out.events[i].access=std::move(access);out.events[i].calculationItem=captured.item.address;out.events[i].calculationLease=captured.item.lease;
  }
  const auto originalCode=PrepareOriginals(context,items,attributes,lookup,qualifiers,out.originalParameters);
  if(originalCode!=Code::Ready)return originalCode;
  // A real worn control uses fresh caches from actual worn observations, never
  // registered calculation objects or a second saved selection.
  std::vector<HeldOriginalParameterItem> wornOriginals;
  const auto wornCode=PrepareOriginals(context,items,attributes,lookup,qualifiers,wornOriginals);
  if(wornCode!=Code::Ready)return wornCode;
  auto worn=saved;worn.equipment.hasReplacement=false;worn.equipment.hasRegistration=false;
  for(auto& row:worn.equipment.slots){row.source=CastEquipmentSource::Original;row.item.reset();}
  worn.attributes={};worn.instances={};worn.instanceOrigins={};
  auto control=BuildNativeEquipmentParameterConsumer(std::move(worn),actor.actor,context.sourceSkill,context.revision,
   {},context.parameterProgram,context.parameterCalls,wornOriginals,NativeParameterViewKind::WornControl);
  if(!control.ready)return Code::Rejected;
  out.wornParameters=std::move(control.binding);
  return Current(actor)?Code::Ready:Code::Rejected;
 }catch(const std::bad_alloc&){return Code::Rejected;}
 catch(...){return Code::NativeFault;}
}
}

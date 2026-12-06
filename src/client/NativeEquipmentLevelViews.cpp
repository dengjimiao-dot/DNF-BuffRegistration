#include "../core/BuffSupportConfig.h"
#include "NativeEquipmentLevelViews.h"
namespace buffreg::client {
namespace {
bool Current(const std::function<bool()>& fn){try{return fn && fn();}catch(...){return false;}}
bool Owned(const NativeLevelSource& source,NativeLevelSourceKind kind){return source.kind==kind && source.address && source.lease;}
bool Identity(const NativeLevelViewInput& view,const EquipmentParameterBinding& identity){
 const auto& a=view.slots;const auto& b=view.role;
 return a.actor==identity.actor && a.sourceSkill==identity.sourceSkill && a.revision==identity.revision &&
  b.actor==a.actor && b.sourceSkill==a.sourceSkill && b.revision==a.revision && RegistrationRoleSkillEnabled(b.job,b.grow,b.skill) &&
  a.parameters.Matches(a.actor,a.sourceSkill,a.revision) && b.parameters.native==a.parameters.native &&
  b.parameters.Matches(a.actor,a.sourceSkill,a.revision) && b.manager.parameterContext==a.parameters.native &&
  view.statusRowsCertified && Owned(view.statusRows,NativeLevelSourceKind::RowList) && Owned(view.finalizer,NativeLevelSourceKind::Finalizer);
}
bool StillCurrent(const NativeLevelViewInput& worn,const NativeLevelViewInput& selected){return Current(worn.slots.current) && Current(worn.role.current) && Current(selected.slots.current) && Current(selected.role.current);}
bool Fail(NativeLevelReadResult& result,const NativeEquipmentAssembly& assembly,bool selected,unsigned slot,const std::string& reason){
 if(selected)for(std::size_t i=0;i<AllSlots.size();++i)if(EquippedPosition(AllSlots[i])==static_cast<int>(slot) && assembly.saved.equipment.slots[i].source==CastEquipmentSource::Registered){
  result.code=NativeLevelReadCode::RetrySlots;result.slotFailures[i]=reason.empty()?"Native selected level source is unavailable.":reason;return false;
 }
 result.code=NativeLevelReadCode::Rejected;return false;
}
bool Capture(const NativeEquipmentAssembly& assembly,NativeSlotCollector& slots,NativeRoleCollector& roles,
 const NativeLevelViewInput& input,bool selected,std::vector<NativeLevelSource>& output,NativeLevelReadResult& result){
 auto slot=slots.CapturePrepared(input.slots);
 if(slot.code!=NativeSlotCaptureCode::Ready){
  const auto state=slots.Diagnostic();if(slot.code==NativeSlotCaptureCode::NativeFault || state.disabled || state.quarantined){result.code=NativeLevelReadCode::NativeFault;return false;}
  if(slot.code==NativeSlotCaptureCode::RetrySlot)return Fail(result,assembly,selected,slot.failedSlot,slot.reason);
  return false;
 }
 for(const auto& source:slot.sources)if(!source.address || !source.lease || (source.kind!=NativeLevelSourceKind::RowList && source.kind!=NativeLevelSourceKind::Attribute))return false;
 auto role=roles.CapturePrepared(input.role);
 if(role.code!=NativeRoleCaptureCode::Ready){
  const auto state=roles.Diagnostic();if(role.code==NativeRoleCaptureCode::NativeFault || state.disabled || state.quarantined){result.code=NativeLevelReadCode::NativeFault;return false;}
  if(role.code==NativeRoleCaptureCode::RetrySlot)return Fail(result,assembly,selected,role.failedSlot,role.reason);
  return false;
 }
 if(!Owned(role.rows,NativeLevelSourceKind::RowList))return false;
 output=std::move(slot.sources);output.push_back(input.statusRows);output.push_back(std::move(role.rows));output.push_back(input.finalizer);return true;
}
}
NativeLevelReadResult CollectNativeLevelViews(const NativeEquipmentAssembly& supplied,NativeSlotCollector& slots,
 NativeRoleCollector& roles,const NativeLevelViewInput& worn,const NativeLevelViewInput& selected){
 // Freeze every structure before invoking any validator or native producer.
 const auto assembly=supplied;auto w=worn,m=selected;NativeLevelReadResult result;
 if(assembly.wornParameters.native){
  w.slots.parameters=w.role.parameters=assembly.wornParameters;w.role.manager.parameterContext=assembly.wornParameters.native;
  m.slots.parameters=m.role.parameters=assembly.parameters;m.role.manager.parameterContext=assembly.parameters.native;
 }
 if(!assembly.ready || !assembly.saved.equipment.valid || !assembly.saved.equipment.hasReplacement ||
  !Identity(w,assembly.parameters) || !Identity(m,assembly.parameters) ||
  w.statusRows.address!=m.statusRows.address || w.statusRows.lease.owner_before(m.statusRows.lease) || m.statusRows.lease.owner_before(w.statusRows.lease) ||
  m.slots.parameters.native!=assembly.parameters.native || !assembly.parameters.native->CastEligible() || !IndependentPreparedLevelViews(w.slots.parameters,m.slots.parameters))return result;
 for(unsigned slot=0;slot<32;++slot){PreparedLevelEquipment source;
  if(!ReadPreparedLevelEquipment(w.slots.parameters,w.slots.actor,w.slots.sourceSkill,w.slots.revision,slot,source) || source.registered)return result;
 }
 for(std::size_t i=0;i<AllSlots.size();++i){const auto slot=EquippedPosition(AllSlots[i]);if(slot<0)continue;PreparedLevelEquipment source;
  if(!ReadPreparedLevelEquipment(m.slots.parameters,m.slots.actor,m.slots.sourceSkill,m.slots.revision,static_cast<unsigned>(slot),source) || source.registered!=(assembly.saved.equipment.slots[i].source==CastEquipmentSource::Registered))return result;
 }
 if(!StillCurrent(w,m))return result;
 std::vector<NativeLevelSource> original,registered;
 if(!Capture(assembly,slots,roles,w,false,original,result) || !Capture(assembly,slots,roles,m,true,registered,result))return result;
 if(!StillCurrent(w,m))return result;
 result.worn=std::move(original);result.selected=std::move(registered);result.code=NativeLevelReadCode::Ready;return result;
}
NativeLevelReadResult CollectBuff38NativeLevels(const PreparationRequest& baseline,const NativeEquipmentAssembly& assembly,
 SkillOps& native,NativeSlotCollector& slots,NativeRoleCollector& roles,const NativeModeCapture& mode,
 const std::vector<unsigned char>& originalFinalizer,const NativeLevelViewInput& worn,const NativeLevelViewInput& selected){
 NativeLevelReadResult rejected;
 if(!mode || !baseline.actor || !baseline.sourceSkill || !baseline.revision || !baseline.classInfo || !baseline.learnedLevel ||
  !baseline.preEquipmentEffectiveLevel || !assembly.ready || !assembly.parameters.Matches(baseline.actor,baseline.sourceSkill,baseline.revision) || !StillCurrent(worn,selected))return rejected;
 auto finalizer=BuildNativeLevelModeProgram(originalFinalizer,*mode.snapshot);if(!finalizer)return rejected;
 auto wornSkill=native.NewControlSkill(baseline.sourceSkill),selectedSkill=native.NewControlSkill(baseline.sourceSkill);
 if(!wornSkill || !selectedSkill || wornSkill.address==baseline.sourceSkill || selectedSkill.address==baseline.sourceSkill || wornSkill.address==selectedSkill.address)return rejected;
 for(const auto* skill:{&wornSkill,&selectedSkill}){native.SetLevel(skill->address,0,baseline.learnedLevel);native.SetLevel(skill->address,1,*baseline.preEquipmentEffectiveLevel);}
 auto w=worn,m=selected;
 w.role.workingSkill=wornSkill.address;w.role.workingSkillLease=std::move(wornSkill.lease);
 m.role.workingSkill=selectedSkill.address;m.role.workingSkillLease=std::move(selectedSkill.lease);
 w.finalizer=m.finalizer=NativeLevelSource::Finalizer(finalizer.entry,std::move(finalizer.lease));
 auto result=CollectNativeLevelViews(assembly,slots,roles,w,m);
 if(result.code!=NativeLevelReadCode::Ready)return result;
 auto captureDependency=[&](unsigned id,const NativeDependentLevel& dep){
  auto dw=native.NewControlSkill(dep.source),dm=native.NewControlSkill(dep.source);
  if(!dw || !dm || dw.address==dep.source || dm.address==dep.source || dw.address==dm.address)return NativeLevelReadResult{};
  auto wd=w,md=m;wd.role.skill=md.role.skill=id;
  wd.role.workingSkill=dw.address;wd.role.workingSkillLease=dw.lease;md.role.workingSkill=dm.address;md.role.workingSkillLease=dm.lease;
  for(auto p:{dw.address,dm.address}){native.SetLevel(p,0,dep.learned);native.SetLevel(p,1,dep.pre);}
  return CollectNativeLevelViews(assembly,slots,roles,wd,md);
 };
 if(baseline.feature){
  auto captured=captureDependency(baseline.feature->skill,baseline.feature->baseline);
  if(captured.code!=NativeLevelReadCode::Ready)return captured;
  result.feature=baseline.feature;result.feature->worn=std::move(captured.worn);result.feature->selected=std::move(captured.selected);
 }
 if(!baseline.fallingSoulDependency)return result;
 const auto dep=*baseline.fallingSoulDependency;
 auto dependency=captureDependency(123,dep);
 if(dependency.code!=NativeLevelReadCode::Ready)return dependency;
 auto bind=[&](NativeLevelSource& tail,std::vector<NativeLevelSource> sources,bool original){
  tail.after=[dep,source=baseline.sourceSkill,sources=std::move(sources),original](SkillOps& ops,std::uintptr_t target,std::uintptr_t context){
   auto working=ops.NewControlSkill(dep.source);if(!working || working.address==dep.source || working.address==target)throw std::runtime_error("Falling Soul private dependency unavailable");
   ops.SetLevel(working.address,0,dep.learned);ops.SetLevel(working.address,1,dep.pre);ApplyNativeLevelSources(ops,working.address,context,123,sources);
   if(original && ops.Level(working.address,1)!=dep.final)throw std::runtime_error("Falling Soul dependency baseline mismatch");
   ops.FinishFallingSoul(target,context,working.address,source);
  };
 };
 bind(result.worn.back(),std::move(dependency.worn),true);bind(result.selected.back(),std::move(dependency.selected),false);
 return result;
}

}

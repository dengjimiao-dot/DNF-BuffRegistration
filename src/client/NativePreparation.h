#pragma once
#include "CastScope.h"
#include "core/CastEquipment.h"
#include "inventory/NativeAttributeSnapshot.h"
#include <vector>
#include <optional>
#include <stdexcept>
#include <functional>
namespace buffreg::client {
struct SkillAllocation {
 std::uintptr_t address=0;
 std::shared_ptr<const void> lease;
 explicit operator bool() const noexcept {return address && static_cast<bool>(lease);}
};
class SkillOps {
public:
 virtual ~SkillOps()=default;
 // Level calculation only: never pass this address to runtime parameter getters.
 // A returned address is usable only while its explicit allocation lease is held.
 virtual SkillAllocation NewSkill(std::uintptr_t source)=0;
 // Control is used only by this level-validation phase, never parameter getters.
 virtual SkillAllocation NewControlSkill(std::uintptr_t source){return NewSkill(source);}
 virtual unsigned Level(std::uintptr_t skill,unsigned index)=0;
 virtual void SetLevel(std::uintptr_t skill,unsigned index,unsigned value)=0;
 virtual void AddEquipmentRows(std::uintptr_t skill,std::uintptr_t rows,std::uintptr_t classInfo, unsigned targetId)=0;
 virtual void AddEquipmentAttribute(std::uintptr_t skill,std::uintptr_t attribute,std::uintptr_t classInfo, unsigned targetId)=0;
 virtual void FinishFallingSoul(std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uintptr_t){throw std::runtime_error("Native Falling Soul finalizer unavailable");}
 virtual void FinishEquipmentLevel(std::uintptr_t skill,std::uintptr_t ownedProgram, unsigned targetId)=0;
};
enum class NativeLevelSourceKind {RowList,Attribute,Finalizer};
// Immutable native input in native stage order; no interpreted amounts or bare pointers.
struct NativeLevelSource {
 NativeLevelSourceKind kind=NativeLevelSourceKind::RowList;
 std::uintptr_t address=0;std::shared_ptr<const void> lease;
 std::function<void(SkillOps&,std::uintptr_t,std::uintptr_t)> after;
 static NativeLevelSource Rows(std::uintptr_t address,std::shared_ptr<const void> lease){return {NativeLevelSourceKind::RowList,address,std::move(lease)};}
 static NativeLevelSource Finalizer(std::uintptr_t entry,std::shared_ptr<const void> lease){return {NativeLevelSourceKind::Finalizer,entry,std::move(lease)};}
 static NativeLevelSource Attribute(const inventory::NativeAttributeSnapshot& value){return {NativeLevelSourceKind::Attribute,value.address,value.lease};}
};
struct NativeDependentLevel {
 std::uintptr_t source=0;unsigned learned=0,pre=0,final=0;
 bool operator==(const NativeDependentLevel& b)const{return source==b.source && learned==b.learned && pre==b.pre && final==b.final;}
};
struct NativeFeatureLevelInput {
 unsigned skill=0;NativeDependentLevel baseline;
 std::vector<NativeLevelSource> worn,selected;
 bool operator==(const NativeFeatureLevelInput& b)const{return skill==b.skill && baseline==b.baseline;}
 bool operator!=(const NativeFeatureLevelInput& b)const{return !(*this==b);}
};
struct PreparationRequest {
 std::optional<NativeFeatureLevelInput> feature;
 std::optional<NativeDependentLevel> fallingSoulDependency;
 std::uintptr_t actor=0,sourceSkill=0,classInfo=0;
 unsigned learnedLevel=0,observedEffectiveLevel=0;
 unsigned targetSkillId=38;
 // Captured after native before-equipment callbacks, before the first source.
 // Absence is never interpreted as learnedLevel or reverse-subtracted gear.
 std::optional<unsigned> preEquipmentEffectiveLevel;
 std::vector<NativeLevelSource> wornLevelSources,selectedLevelSources;
 std::uint64_t revision=0;
 EquipmentParameterBinding equipmentParameters;
 std::shared_ptr<const NativeEventContext> equipmentEvents;
 // Exact natural-rebuild receipt used by a deferred native baseline verifier.
 std::uint64_t baselineSequence=0;std::optional<std::uint32_t> baselineGeneration;
 bool baselineCertified=false;
 std::shared_ptr<const CastEquipmentSnapshot> equipment;
 std::vector<inventory::NativeAttributeSnapshot> attributes;
};
enum class PrepareStatus {Ready,UntrustedBaseline,Unlearned,UnaccountedSource,UnownedObject,UnsupportedSource};
struct PreparationResult {PrepareStatus status;std::shared_ptr<const Workset> work;};
inline void ApplyNativeLevelSources(SkillOps& native,std::uintptr_t skill,std::uintptr_t classInfo,unsigned targetId,const std::vector<NativeLevelSource>& sources){
 for(const auto& source:sources){
  if(source.kind==NativeLevelSourceKind::Attribute)native.AddEquipmentAttribute(skill,source.address,classInfo,targetId);
  else if(source.kind==NativeLevelSourceKind::RowList)native.AddEquipmentRows(skill,source.address,classInfo,targetId);
  else native.FinishEquipmentLevel(skill,source.address,targetId);
  if(source.after)source.after(native,skill,classInfo);
 }
}
inline std::optional<unsigned> ReplayFeatureLevel(SkillOps& native,const NativeFeatureLevelInput& feature,std::uintptr_t classInfo,bool selected){
 if(!feature.skill || !feature.baseline.source)return {};
 const auto& sources=selected?feature.selected:feature.worn;
 if(sources.empty() || sources.back().kind!=NativeLevelSourceKind::Finalizer)return {};
 unsigned finalizers=0;
 for(const auto& source:sources){
  if(!source.address || !source.lease)return {};
  if(source.kind==NativeLevelSourceKind::Finalizer)++finalizers;
  else if(source.kind!=NativeLevelSourceKind::RowList && source.kind!=NativeLevelSourceKind::Attribute)return {};
 }
 if(finalizers!=1)return {};
 auto skill=native.NewControlSkill(feature.baseline.source);if(!skill || skill.address==feature.baseline.source)return {};
 native.SetLevel(skill.address,0,feature.baseline.learned);native.SetLevel(skill.address,1,feature.baseline.pre);
 ApplyNativeLevelSources(native,skill.address,classInfo,feature.skill,sources);
 if(native.Level(skill.address,0)!=feature.baseline.learned)return {};
 return native.Level(skill.address,1);
}
inline PreparationResult PrepareLevelWorkset(SkillOps& native,const PreparationRequest& input){
 if(!input.baselineCertified || !input.preEquipmentEffectiveLevel || !input.actor || !input.sourceSkill || !input.classInfo)
  return {PrepareStatus::UntrustedBaseline,{}};
 if(!input.learnedLevel)return {PrepareStatus::Unlearned,{}};
 // Reject the complete input before creating or mutating any native work object.
 for(const auto* sources:{&input.wornLevelSources,&input.selectedLevelSources}){
  unsigned finalizers=0;
  for(std::size_t i=0;i<sources->size();++i){const auto& source=(*sources)[i];
   if(source.kind!=NativeLevelSourceKind::RowList && source.kind!=NativeLevelSourceKind::Attribute && source.kind!=NativeLevelSourceKind::Finalizer)return {PrepareStatus::UnsupportedSource,{}};
   if(!source.address || !source.lease)return {PrepareStatus::UnownedObject,{}};
   if(source.kind==NativeLevelSourceKind::Finalizer && (++finalizers!=1 || i+1!=sources->size()))return {PrepareStatus::UnsupportedSource,{}};
  }
  if(finalizers!=1)return {PrepareStatus::UnsupportedSource,{}};
 }
 for(const auto& attribute:input.attributes)if(!attribute)return {PrepareStatus::UnownedObject,{}};
 {
  const auto control=native.NewControlSkill(input.sourceSkill);
  if(!control)return {PrepareStatus::UnownedObject,{}};
  native.SetLevel(control.address,0,input.learnedLevel);native.SetLevel(control.address,1,*input.preEquipmentEffectiveLevel);
  ApplyNativeLevelSources(native,control.address,input.classInfo,input.targetSkillId,input.wornLevelSources);
  if(native.Level(control.address,1)!=input.observedEffectiveLevel)return {PrepareStatus::UnaccountedSource,{}};
 }
 const auto registered=native.NewSkill(input.sourceSkill);
 if(!registered)return {PrepareStatus::UnownedObject,{}};
 native.SetLevel(registered.address,0,input.learnedLevel);native.SetLevel(registered.address,1,*input.preEquipmentEffectiveLevel);
 ApplyNativeLevelSources(native,registered.address,input.classInfo,input.targetSkillId,input.selectedLevelSources);
 auto work=std::make_shared<Workset>();work->actor=input.actor;work->sourceSkill=input.sourceSkill;
 work->nativeSkill=registered.address;work->nativeLease=registered.lease;
 if(input.equipment)work->equipment=std::make_shared<const CastEquipmentSnapshot>(*input.equipment);
 for(const auto& attribute:input.attributes)work->attributeLeases.push_back(attribute.lease);
 for(const auto& source:input.selectedLevelSources)work->attributeLeases.push_back(source.lease);
 work->equipmentParameters=input.equipmentParameters;work->equipmentEvents=input.equipmentEvents;
 if(input.feature){
  const auto original=ReplayFeatureLevel(native,*input.feature,input.classInfo,false);
  if(!original || *original!=input.feature->baseline.final)return {PrepareStatus::UnaccountedSource,{}};
  const auto selected=ReplayFeatureLevel(native,*input.feature,input.classInfo,true);
  if(!selected)return {PrepareStatus::UnownedObject,{}};
  work->feature={input.feature->baseline.source,input.feature->skill,*selected};
 }
 work->level=native.Level(registered.address,1);work->revision=input.revision;
 return {PrepareStatus::Ready,std::move(work)};
}
}

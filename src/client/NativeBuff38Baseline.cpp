#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeBuff38Baseline.h"
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;
void Clear(PreparationRequest& output){output={};}
bool Same(const NativeRebuildObservation& a,const NativeRebuildObservation& b)noexcept{
 return a.code==NativeRebuildReadCode::Observed && b.code==a.code && a.actor==b.actor && a.sourceSkill==b.sourceSkill && a.sequence==b.sequence && a.generation==b.generation && a.learned==b.learned && a.preEquipment==b.preEquipment && a.finalEffective==b.finalEffective;
}
Buff38BaselineCode ReadCpp(SkillOps& native,NativeBuff38IdentityBlock block,NativeObservedRebuildReader read,Ptr actor,Ptr skill,std::uint64_t revision,PreparationRequest& output){
 using Code=Buff38BaselineCode;Clear(output);
 try{
  if(!block || !read || !revision)return Code::InvalidArgument;
  const BuffSupport* target=nullptr;
  if(ReadNativeBuff38CastIdentity(block,actor,skill,&target)!=NativeBuff38CastReadCode::Target)return Code::NotTarget;
  const auto before=read(actor,skill);
  if(before.code!=NativeRebuildReadCode::Observed || before.actor!=actor || before.sourceSkill!=skill || !before.sequence || !before.learned)return Code::Unavailable;
  std::array<unsigned,5> context{},afterContext{};
  if(!block(actor+0x3880,context.data(),20) || native.Level(skill,0)!=before.learned || native.Level(skill,1)!=before.finalEffective)return Code::ChangedDuringRead;
  const auto after=read(actor,skill);
  if(!Same(before,after) || !block(actor+0x3880,afterContext.data(),20) || context!=afterContext || ReadNativeBuff38CastIdentity(block,actor,skill)!=NativeBuff38CastReadCode::Target)return Code::ChangedDuringRead;
  if(target->skill.jobId==4 && target->skill.skillId==131){
   std::uint32_t dep=0;if(!block(actor+0x3cf0+123*4,&dep,4) || !dep)return Code::Unavailable;
   const auto d=read(actor,dep);if(d.code!=NativeRebuildReadCode::Observed || d.actor!=actor || d.sourceSkill!=dep || d.sequence!=before.sequence || d.generation!=before.generation)return Code::Unavailable;
   output.fallingSoulDependency=NativeDependentLevel{dep,d.learned,d.preEquipment,d.finalEffective};
  }
  if(const auto* feature=FindBuffFeatureDependency(target->skill)){
   std::uint32_t dep=0;if(!block(actor+0x3cf0+feature->skill.skillId*4,&dep,4))return Code::Unavailable;
   if(dep){const auto d=read(actor,dep);
    if(d.code!=NativeRebuildReadCode::Observed || d.actor!=actor || d.sourceSkill!=dep || d.sequence!=before.sequence || d.generation!=before.generation)return Code::Unavailable;
    NativeFeatureLevelInput input;input.skill=feature->skill.skillId;input.baseline={dep,d.learned,d.preEquipment,d.finalEffective};output.feature=std::move(input);
   }
  }
  // Validated actor +9DC is original01833A90: LEA EAX,[ECX+3880]; RET.
  // Reuse the actual class/grow context, without invoking a synthetic actor getter.
  output.targetSkillId=target->skill.skillId;output.actor=actor;output.sourceSkill=skill;output.revision=revision;output.classInfo=actor+0x3880;output.learnedLevel=before.learned;output.preEquipmentEffectiveLevel=before.preEquipment;output.observedEffectiveLevel=before.finalEffective;output.baselineSequence=before.sequence;output.baselineGeneration=before.generation;
  return Code::Observed;
 }catch(...){Clear(output);return Code::NativeFault;}
}
bool Sources(const std::vector<NativeLevelSource>& rows){
 unsigned finalizers=0;for(std::size_t i=0;i<rows.size();++i){const auto& row=rows[i];if(!row.address || !row.lease)return false;if(row.kind==NativeLevelSourceKind::Finalizer){if(++finalizers!=1 || i+1!=rows.size())return false;}else if(row.kind!=NativeLevelSourceKind::RowList && row.kind!=NativeLevelSourceKind::Attribute)return false;}return finalizers==1;
}
bool Matches(const PreparationRequest& observed,const PreparationRequest& input){
 return observed.feature==input.feature && observed.fallingSoulDependency==input.fallingSoulDependency && observed.actor==input.actor && observed.sourceSkill==input.sourceSkill && observed.revision==input.revision && observed.classInfo==input.classInfo && observed.learnedLevel==input.learnedLevel && observed.preEquipmentEffectiveLevel==input.preEquipmentEffectiveLevel && observed.observedEffectiveLevel==input.observedEffectiveLevel && observed.baselineSequence==input.baselineSequence && observed.baselineGeneration==input.baselineGeneration;
}
NativeBaselineValidationCode VerifyCpp(SkillOps& native,NativeBuff38IdentityBlock block,NativeObservedRebuildReader read,const PreparationRequest& input){
 using Code=NativeBaselineValidationCode;
 try{
  if(!Sources(input.wornLevelSources) || !input.baselineSequence || !input.baselineGeneration)return Code::Rejected;
  PreparationRequest observed;const auto first=ReadCpp(native,block,read,input.actor,input.sourceSkill,input.revision,observed);if(first==Buff38BaselineCode::NativeFault)return Code::NativeFault;if(first!=Buff38BaselineCode::Observed || !Matches(observed,input))return Code::Rejected;
  std::array<unsigned,5> classBefore{},classAfter{};if(!block(input.classInfo,classBefore.data(),20))return Code::Rejected;
  const auto control=native.NewControlSkill(input.sourceSkill);if(!control)return Code::Rejected;
  native.SetLevel(control.address,0,input.learnedLevel);native.SetLevel(control.address,1,*input.preEquipmentEffectiveLevel);ApplyNativeLevelSources(native,control.address,input.classInfo,input.targetSkillId,input.wornLevelSources);
  if(native.Level(control.address,0)!=input.learnedLevel || native.Level(control.address,1)!=input.observedEffectiveLevel)return Code::Rejected;
  if(input.feature){const auto value=ReplayFeatureLevel(native,*input.feature,input.classInfo,false);if(!value || *value!=input.feature->baseline.final)return Code::Rejected;}
  PreparationRequest after;const auto last=ReadCpp(native,block,read,input.actor,input.sourceSkill,input.revision,after);if(last==Buff38BaselineCode::NativeFault)return Code::NativeFault;if(last!=Buff38BaselineCode::Observed || !Matches(after,input))return Code::Rejected;
  if(!block(input.classInfo,classAfter.data(),20) || classBefore!=classAfter)return Code::Rejected;
  return Code::Verified;
 }catch(...){return Code::NativeFault;}
}
}
Buff38BaselineCode ReadBuff38NativeBaseline(SkillOps& native,NativeBuff38IdentityBlock block,NativeObservedRebuildReader read,Ptr actor,Ptr skill,std::uint64_t revision,PreparationRequest& output){
 Clear(output);__try{return ReadCpp(native,block,read,actor,skill,revision,output);}__except(EXCEPTION_EXECUTE_HANDLER){Clear(output);return Buff38BaselineCode::NativeFault;}
}
NativeBaselineValidationCode VerifyBuff38NativeBaseline(SkillOps& native,NativeBuff38IdentityBlock block,NativeObservedRebuildReader read,const PreparationRequest& input){
 __try{return VerifyCpp(native,block,read,input);}__except(EXCEPTION_EXECUTE_HANDLER){return NativeBaselineValidationCode::NativeFault;}
}
}

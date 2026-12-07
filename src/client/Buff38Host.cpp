#include "../core/BuffSupportConfig.h"
#include "Buff38Host.h"
#include "Buff38NativeHost.h"
#include "CastInputProvider.h"
#include <stdexcept>
namespace buffreg::client {
namespace {
std::atomic<Buff38Host*> boundHost{nullptr};
bool ReadBoundHost(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,PreparationRequest& out){
 const auto host=boundHost.load();return host && host->Provide(actor,skill,revision,out);
}
bool SupportedRole(const Buff38HostRole& role){
 if(!FindRegistrationBuff(role.job,role.grow) || !role.roleEpoch || !role.readEpoch)return false;
 RegistrationProfile profile;profile.owner=role.owner;profile.jobId=role.job;profile.growType=role.grow;
 return ValidateProfile(profile).ok();
}
bool SameRole(const Buff38HostRole& a,const Buff38HostRole& b){
 return a.owner==b.owner && a.job==b.job && a.grow==b.grow &&
  a.roleEpoch==b.roleEpoch && a.readEpoch==b.readEpoch && a.targetSkillId==b.targetSkillId;
}
}
struct Buff38Host::NativeComposition {
 Buff38RoleReader role;Buff38NativeHostServices services;Buff38HostRole currentRole;
 PreparationRequest baseline;std::shared_ptr<const Buff38NativeCastInputs> inputs;
 NativeComposition(Buff38RoleReader r,const Buff38NativeHostServices& s):role(std::move(r)),services(s){
  if(!role || !services.block || !services.observed || !services.readInputs)throw std::invalid_argument("Native host requires actual role, baseline and input readers.");
 }
 bool ReadRole(std::uintptr_t actor,std::uintptr_t skill,Buff38HostRole& out){
  if(!role(actor,skill,out))return false;currentRole=out;return true;
 }
 bool ReadBaseline(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,PreparationRequest& out){
  baseline={};inputs.reset();
  const auto baselineCode=ReadBuff38NativeBaseline(services.levels.skills,services.block,services.observed,actor,skill,revision,out);
  if(baselineCode!=Buff38BaselineCode::Observed){ReportBuff38Native(services.diagnostic,"baseline_read",static_cast<unsigned>(baselineCode),static_cast<unsigned>(services.observed(actor,skill).code));return false;}
  auto next=std::make_shared<Buff38NativeCastInputs>();
  if(!services.readInputs(actor,skill,revision,currentRole,*next)){ReportBuff38Native(services.diagnostic,"baseline_inputs",0);return false;}
  if(next->equipment.actor.actor!=actor){ReportBuff38Native(services.diagnostic,"baseline_inputs",1);return false;}
  const auto* buff=FindRegistrationBuff(currentRole.job,currentRole.grow,out.targetSkillId);
  if(!buff)return false;
  next->equipment.sourceSkill=skill;next->equipment.revision=revision;
  for(auto* view:{&next->worn,&next->selected}){
   view->slots.actor=view->role.actor=actor;view->slots.sourceSkill=view->role.sourceSkill=skill;view->slots.revision=view->role.revision=revision;
   view->role.job=currentRole.job;view->role.grow=currentRole.grow;view->role.skill=buff->skill.skillId;
   view->slots.actorLease=view->role.actorLease=next->equipment.actor.actorLease;
   view->slots.nativeCallBorrowed=view->role.nativeCallBorrowed=next->equipment.actor.nativeCallBorrowed;
   if(!view->slots.current)view->slots.current=next->equipment.actor.current;
   if(!view->role.current)view->role.current=next->equipment.actor.current;
  }
  baseline=out;inputs=std::move(next);return true;
 }
 NativeLevelAttemptCode Prepare(const inventory::SavedCastEquipment& saved,NativeLevelAttemptInputs& out){
  if(!inputs)return NativeLevelAttemptCode::Rejected;
  return PrepareBuff38EquipmentInputs(saved,inputs->equipment,services.items,services.levels.attributes,services.sets,services.qualifiers,out,inputs);
 }
 NativeLevelReadResult Collect(const NativeEquipmentAssembly& final){
  if(!inputs)return {};
  return CaptureBuff38NativeLevels(baseline,final,inputs->equipment.actor,currentRole.roleEpoch,currentRole.readEpoch,services.levels,inputs->worn,inputs->selected);
 }
 NativeBaselineValidationCode Verify(const PreparationRequest& request){return VerifyBuff38NativeBaseline(services.levels.skills,services.block,services.observed,request);}
};
Buff38Host::Buff38Host(std::filesystem::path root,inventory::NativeFeatureEquipmentReader& reader,
 inventory::NativeAttributeSnapshotter& attributes,inventory::NativeInstanceSnapshotter& instances,Buff38RoleReader role,const Buff38NativeHostServices& services):
 Buff38Host(std::move(root),reader,attributes,instances,std::make_shared<NativeComposition>(std::move(role),services)){
 if(&attributes!=&services.levels.attributes)throw std::invalid_argument("Native host and collectors must share their attribute pool.");
}
Buff38Host::Buff38Host(std::filesystem::path root,inventory::NativeFeatureEquipmentReader& reader,
 inventory::NativeAttributeSnapshotter& attributes,inventory::NativeInstanceSnapshotter& instances,std::shared_ptr<NativeComposition> composition):
 Buff38Host(std::move(root),reader,attributes,instances,
  [composition](auto a,auto s,auto& out){return composition->ReadRole(a,s,out);},
  [composition](auto a,auto s,auto revision,auto& out){return composition->ReadBaseline(a,s,revision,out);},
  [composition](const auto& saved,auto& out){return composition->Prepare(saved,out);},
  [composition](const auto& final){return composition->Collect(final);},
  [composition](const auto& request){return composition->Verify(request);}){nativeComposition_=std::move(composition);}
Buff38Host::Buff38Host(std::filesystem::path root,inventory::NativeFeatureEquipmentReader& reader,
 inventory::NativeAttributeSnapshotter& attributes,inventory::NativeInstanceSnapshotter& instances,
 Buff38RoleReader role,Buff38BaselineReader baseline,NativeLevelAttemptFactory factory,NativeDetailedLevelCollector collect,NativeBaselineValidator validate):
 store_(std::move(root)),reader_(reader),attributes_(attributes),instances_(instances),
 role_(std::move(role)),baseline_(std::move(baseline)),preparer_(std::move(factory),std::move(collect),std::move(validate)){}
Buff38Host::~Buff38Host(){UnbindCastInputProvider();}
bool Buff38Host::BindCastInputProvider()noexcept{
 if(std::this_thread::get_id()!=thread_ || inside_ || stopped_ || !nativeComposition_)return false;
 if(boundHost.load()==this)return castInputProvider.load()==&ReadBoundHost;
 Buff38Host* absent=nullptr;if(!boundHost.compare_exchange_strong(absent,this))return false;
 CastInputProvider empty=nullptr;if(castInputProvider.compare_exchange_strong(empty,&ReadBoundHost))return true;
 auto own=this;boundHost.compare_exchange_strong(own,nullptr);return false;
}
void Buff38Host::UnbindCastInputProvider()noexcept{
 if(boundHost.load()!=this)return;
 CastInputProvider installed=&ReadBoundHost;castInputProvider.compare_exchange_strong(installed,nullptr);
 auto own=this;boundHost.compare_exchange_strong(own,nullptr);
}
bool Buff38Host::Provide(std::uintptr_t actor,std::uintptr_t skill,std::uint64_t revision,PreparationRequest& out){
 out={};
 // Avoid touching owner-thread diagnostic storage from foreign threads.
 if(std::this_thread::get_id()!=thread_)return false;
 diagnostic_={};
 const auto reject=[&](Buff38HostCode code){diagnostic_.code=code;return false;};
 if(stopped_)return reject(Buff38HostCode::Stopped);
 if(inside_)return reject(Buff38HostCode::Reentrant);
 if(!actor || !skill || !revision)return reject(Buff38HostCode::InvalidArgument);
 struct Active {bool& flag;explicit Active(bool& f):flag(f){flag=true;}~Active(){flag=false;}} active(inside_);
 try{
  Buff38HostRole before,after;
  if(!role_ || !role_(actor,skill,before) || !SupportedRole(before) ||
   !reader_.IsCurrent(actor,before.roleEpoch,before.readEpoch))return reject(Buff38HostCode::RoleUnavailable);
  const auto* target=FindRegistrationBuff(before.job,before.grow,before.targetSkillId);
  if(!target)return reject(Buff38HostCode::RoleUnavailable);
  const bool dependency=target->skill==ElementalRuneDependency.skill || IsFrozenEquipmentLevelDependency(target->skill);
  if(IsFrozenEquipmentLevelDependency(target->skill) && !frozenDependencySources)return reject(Buff38HostCode::InvalidArgument);
  const auto plan=target->skill==ElementalRuneDependency.skill?SkillKey{3,29}:IsFrozenEquipmentLevelDependency(target->skill)?frozenDependencySources->skill:target->skill;
  auto saved=inventory::ReadSavedCastEquipment(store_,before.owner,plan,reader_,actor,
   before.roleEpoch,before.readEpoch,&attributes_,&instances_,dependency?frozenDependencySources:nullptr);
  if(dependency)saved.equipment.skill=target->skill;
  diagnostic_.load=saved.load;diagnostic_.reads=saved.reads;diagnostic_.equipment=saved.equipment;
  if(!saved.load.ok())return reject(Buff38HostCode::SavedPlanUnavailable);
  if(!saved.equipment.valid || !saved.equipment.hasReplacement)return reject(Buff38HostCode::NoReplacement);
  PreparationRequest baseline;
  if(!baseline_ || !baseline_(actor,skill,revision,baseline) || baseline.actor!=actor ||
   baseline.sourceSkill!=skill || baseline.revision!=revision || (!baseline.baselineCertified && !preparer_.CanValidateBaseline()) ||
   !baseline.preEquipmentEffectiveLevel || !baseline.classInfo || !baseline.learnedLevel)
   return reject(Buff38HostCode::BaselineRejected);
  // A baseline callback may observe a role transition. Reject before invoking
  // any selected-equipment/native cache factory for the captured old role.
  if(!role_(actor,skill,after) || !SameRole(before,after) ||
   !reader_.IsCurrent(actor,before.roleEpoch,before.readEpoch))return reject(Buff38HostCode::RoleChanged);
  auto prepared=preparer_.Prepare(std::move(baseline),std::move(saved));
  diagnostic_.preparation=std::move(prepared.diagnostic);
  if(prepared.code!=NativeLevelRetryCode::Ready)return reject(Buff38HostCode::NativeRejected);
  if(!role_(actor,skill,after) || !SameRole(before,after) ||
   !reader_.IsCurrent(actor,before.roleEpoch,before.readEpoch))return reject(Buff38HostCode::RoleChanged);
  diagnostic_.equipment=*prepared.request.equipment;
  out=std::move(prepared.request);diagnostic_.code=Buff38HostCode::Ready;return true;
 }catch(...){out={};return reject(Buff38HostCode::ProviderFailure);}
}
bool Buff38Host::Stop()noexcept{
 if(std::this_thread::get_id()!=thread_ || inside_)return false;
 stopped_=true;UnbindCastInputProvider();if(!preparer_.Stop())return false;
 if(nativeComposition_){nativeComposition_->inputs.reset();nativeComposition_->baseline={};}return true;
}
}

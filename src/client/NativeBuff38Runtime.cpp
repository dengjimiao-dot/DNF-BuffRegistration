#include "NativeBuff38Runtime.h"
#include "NativeSlotLevelProfile.h"
#include "NativeRoleProducerProfile.h"
#include "inventory/NativeExtraLevelProfile.h"
#include "inventory/NativeTitleLevelProfile.h"
#include "inventory/NativeEnchantLevelProfile.h"
#include "Win32NativeEventCalls.h"
#include "Win32NativeParameterProgram.h"
#include "inventory/NativeSetAttributeRead.h"
#include <stdexcept>
namespace buffreg::client {
bool CaptureBuff38NativePrograms(NativeBuff38IdentityBlock read,Buff38NativePrograms& out){
 out={};if(!read)return false;
 try{
  auto bytes=[&](std::uintptr_t at,std::size_t size){std::vector<unsigned char> data(size);if(!read(at,data.data(),size))throw std::runtime_error("Native program unavailable");return data;};
  Buff38NativePrograms next;
  next.slots=BuildNativeSlotProgram(bytes(slotprofile::Origin,slotprofile::Size));
  next.extra=inventory::BuildNativeExtraLevelProgram(bytes(inventory::extraprofile::Origin,inventory::extraprofile::Size));
  next.title=inventory::BuildNativeTitleLevelProgram(bytes(inventory::titleprofile::Origin,inventory::titleprofile::Size));
  next.enchant=inventory::BuildNativeEnchantLevelProgram(bytes(inventory::enchantprofile::Origin,inventory::enchantprofile::Size));
  next.rows=BuildNativeRoleRowProgram(bytes(0x1877420,0x16a));
  std::array<std::vector<unsigned char>,4> seeds;
  for(unsigned i=0;i<4;++i)seeds[i]=bytes(role_producer_profile::Origins[i],role_producer_profile::Sizes[i]+0x400);
  auto gate=bytes(role_producer_profile::GateOrigin,role_producer_profile::GateSize);seeds[3].insert(seeds[3].end(),gate.begin(),gate.end());
  next.roles=BuildBoundNativeRoleProducerProgram(seeds);if(!next)return false;
  out=std::move(next);return true;
 }catch(...){return false;}
}
namespace {
// Registration availability is structural; actor qualification is run ONCE by
// the native preparation factory, not here and again during calculation.
bool RegistrationSource(const NativeBuff38RuntimeOptions& options,const NativeParameterCalls& calls,std::uintptr_t actor,std::uintptr_t item,Slot slot){
 if(!actor || item<0x10000 || item>0xffffde00u || !options.block)return false;
 ClientEquipmentCandidate candidate;candidate.slot=slot;candidate.readSucceeded=candidate.eligible=true;
 if(!options.block(item+0x20,&candidate.templateId,4) || !options.block(item+0x2d4,&candidate.qualitySeed,4))return false;
 return calls.Supported(item,candidate);
}
}
struct NativeBuff38Runtime::State {
 const std::thread::id thread=std::this_thread::get_id();NativeBuff38RuntimeOptions options;
 NativeBuff38RoleBinding role;
 std::shared_ptr<const NativeParameterCalls> parameters;std::shared_ptr<const NativeEventCalls> events;
 inventory::NativeAttributeSnapshotter attributes;inventory::NativeInstanceSnapshotter instances;
 inventory::NativeCalculationItemPool items;NativeQualificationCachePool qualifiers;
 std::unique_ptr<inventory::NativeSetAttributeLookup> sets;
 std::unique_ptr<inventory::NativeFeatureEquipmentReader> equipment;std::unique_ptr<NativeActorQualificationReader> actors;
 std::unique_ptr<NativeActorLevelStateRowsReader> states;std::unique_ptr<NativeRoleManagerReader> managers;std::unique_ptr<NativeLevelModeReader> modes;
 std::shared_ptr<NativeSlotCalls> slotCalls;std::shared_ptr<NativeRoleCalls> roleCalls;
 std::shared_ptr<inventory::NativeSource3LevelCollector> source3;
 std::unique_ptr<NativeSlotCollector> slots;std::unique_ptr<NativeRoleCollector> roles;
 std::unique_ptr<inventory::NativeDragReader> drag;std::unique_ptr<ui::LocalRegistrationController> editor;std::unique_ptr<ui::NativeRegistrationBridge> uiBridge;std::unique_ptr<ui::RegistrationUiPump> uiPump;
 std::unique_ptr<NativeBuff38GameSources> sources;std::unique_ptr<NativeBuff38LevelServices> levels;std::unique_ptr<Buff38Host> host;
 explicit State(NativeBuff38RuntimeOptions in):options(std::move(in)),role(options.realm,options.account,options.block),
  parameters(MakeWin32NativeParameterCalls(options.parameterBridge,options.parameterBridgeLease)),
  events(MakeWin32NativeEventCalls(options.eventBridge,options.eventBridgeLease,parameters,options.diagnostic,[code=options.code](auto actor,const auto& clones,auto& active){return code && PrepareNativeSetActivity(actor,clones,active,code->item.count);})),
  attributes(inventory::OpenNativeAttributeOps()),instances(inventory::OpenNativeInstanceOps()),
  items(inventory::OpenNativeCalculationItemCalls(parameters)),qualifiers(OpenNativeQualificationCacheOps()){}
 bool CreateUi(){
  if(!host || options.layout.empty())return false;
  auto valid=[this](std::uint64_t r,std::uint64_t e){return role.IsCurrent(r,e);};
  drag=inventory::OpenNativeDragReader(valid);if(!drag)return false;
  editor=std::make_unique<ui::LocalRegistrationController>(host->Store(),[this](const auto& owner,auto epoch){ui::UiRoleBinding current;return role.ReadUi(current) && current.owner==owner && current.epoch==epoch;});
  uiBridge=std::make_unique<ui::NativeRegistrationBridge>(*editor,*drag,*equipment,[this](ui::UiReadContext& out){ui::UiRoleBinding binding;std::uintptr_t actor=0;if(!role.ReadUi(binding) || !options.block(0x3b3dfb8,&actor,4) || !actor || !role.IsCurrent(binding.epoch,binding.epoch))return false;out={actor,binding.epoch,binding.epoch};return true;});
  uiPump=std::make_unique<ui::RegistrationUiPump>(*editor,*uiBridge,[this](auto& out){return role.ReadUi(out);},options.layout.wstring(),ui::NativeRegistrationWindowDriver());return true;
 }
 bool Create(SkillOps& skills){
  if(!parameters || !events)return false;
  auto valid=[this](std::uint64_t r,std::uint64_t e){return role.IsCurrent(r,e);};
  sets=inventory::OpenNativeSetAttributeLookup();
  equipment=inventory::OpenNativeFeatureEquipmentReader(valid,[this](auto actor,auto item,auto slot){return RegistrationSource(options,*parameters,actor,item,slot);});
  actors=OpenNativeActorQualificationReader(valid);states=OpenNativeActorLevelStateRowsReader();managers=OpenNativeRoleManagerReader(options.block);modes=OpenNativeLevelModeReader(valid);
  slotCalls=MakeWin32NativeSlotCalls();roleCalls=MakeWin32NativeRoleCalls();
  if(!sets || !equipment || !actors || !states || !managers || !modes || !slotCalls || !roleCalls || attributes.Diagnostic().disabled || instances.Diagnostic().disabled || items.Diagnostic().disabled || qualifiers.Diagnostic().disabled)return false;
  source3=std::make_shared<inventory::NativeSource3LevelCollector>(options.programs.extra,options.programs.title,options.programs.enchant,attributes);
  slots=std::make_unique<NativeSlotCollector>(options.programs.slots,attributes);roles=std::make_unique<NativeRoleCollector>(options.programs.roles,options.programs.rows,attributes);
  sources=std::make_unique<NativeBuff38GameSources>(NativeBuff38GameSourceServices{*equipment,*actors,attributes,instances,options.code,parameters,events,slotCalls,roleCalls,source3,options.diagnostic});
  levels=std::make_unique<NativeBuff38LevelServices>(NativeBuff38LevelServices{skills,*slots,*roles,*states,*managers,*modes,attributes,options.code->levelFinalizer});
  Buff38NativeHostServices services{*levels,items,*sets,qualifiers,options.block,options.observed,[this](auto actor,auto skill,auto revision,const auto& binding,auto& out){return sources->Read(actor,skill,revision,binding,out);},options.diagnostic};
  host=std::make_unique<Buff38Host>(options.profiles,*equipment,attributes,instances,[this](auto actor,auto skill,auto& out){return role.ReadCast(actor,skill,out);},services);return true;
 }
};
NativeBuff38Runtime::NativeBuff38Runtime(std::unique_ptr<State> state):state_(std::move(state)){}
NativeBuff38Runtime::~NativeBuff38Runtime()=default;
std::unique_ptr<NativeBuff38Runtime> NativeBuff38Runtime::Open(NativeBuff38RuntimeOptions options,SkillOps& skills){
 if(options.profiles.empty() || options.realm.empty() || options.account.empty() || !options.block || !options.observed || !options.code || !*options.code || !options.programs || !options.parameterBridge || !options.eventBridge || !options.parameterBridgeLease || !options.eventBridgeLease)return {};
 try{auto state=std::make_unique<State>(std::move(options));if(!state->Create(skills))return {};return std::unique_ptr<NativeBuff38Runtime>(new NativeBuff38Runtime(std::move(state)));}catch(...){return {};}
}
bool NativeBuff38Runtime::Bind()noexcept{return state_->host && state_->host->BindCastInputProvider();}
bool NativeBuff38Runtime::TickUi(bool toggle)noexcept{
 auto& s=*state_;if(std::this_thread::get_id()!=s.thread || !s.host)return false;
 try{if(!s.uiPump && !s.CreateUi())return false;return s.uiPump->Tick(toggle);}catch(...){return false;}
}
bool NativeBuff38Runtime::Collect()noexcept{
 auto& s=*state_;if(std::this_thread::get_id()!=s.thread)return false;
 const bool items=s.items.Collect(),qualifiers=s.qualifiers.Collect(),instances=s.instances.Collect(),attributes=s.attributes.Collect();return items && qualifiers && instances && attributes;
}
bool NativeBuff38Runtime::Stop()noexcept{
 auto& s=*state_;if(std::this_thread::get_id()!=s.thread)return false;
 if(s.uiPump && !s.uiPump->Stop())return false;
 if(s.drag)s.drag->Disable();
 s.uiPump.reset();s.uiBridge.reset();s.editor.reset();s.drag.reset();
 if(s.host){if(!s.host->Stop())return false;s.host.reset();}
 if(!s.slots->Stop() || !s.roles->Stop() || !s.source3->Stop())return false;
 if(!s.items.Stop() || !s.qualifiers.Stop() || !s.instances.Stop() || !s.attributes.Stop())return false;
 return s.role.Stop();
}
ui::WindowStatus NativeBuff38Runtime::UiStatus()const noexcept{return state_->uiPump?state_->uiPump->Status():ui::WindowStatus::Dormant;}
Buff38Host& NativeBuff38Runtime::Host()noexcept{return *state_->host;}
NativeBuff38RoleBinding& NativeBuff38Runtime::Role()noexcept{return state_->role;}
}

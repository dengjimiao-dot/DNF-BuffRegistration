#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeRoleManagerRead.h"
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;using Code=NativeRoleManagerReadCode;
bool Block(Ptr at,void* out,std::size_t count)noexcept{__try{std::memcpy(out,reinterpret_cast<const void*>(at),count);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool Current(const NativeActorQualificationInput& input)noexcept{try{return input.current && input.current();}catch(...){return false;}}
bool Profile(NativeBuff38IdentityBlock read)noexcept{
 const unsigned char expectedCaller[]={0x8b,0x0d,0x48,0xdc,0x9a,0x03,0x57,0xe8,0x20,0xfc,0x3e,0xff};
 const unsigned char expectedGetter[]={0x8d,0x41,0x30,0xc3};
 unsigned char caller[sizeof(expectedCaller)]{},getter[sizeof(expectedGetter)]{};
 return read && read(0x1877404,caller,sizeof(caller)) && read(0x13085b0,getter,sizeof(getter)) &&
  !std::memcmp(caller,expectedCaller,sizeof(caller)) && !std::memcmp(getter,expectedGetter,sizeof(getter));
}
}
struct NativeRoleManagerReader::State {
 NativeBuff38IdentityBlock read;const std::thread::id thread=std::this_thread::get_id();
 explicit State(NativeBuff38IdentityBlock block):read(block){}
 bool Observe(Ptr& manager,Ptr& source)const noexcept{
  manager=source=0;return read(0x39adc48,&manager,4) && manager>=0x10000 && manager<=0xffffffd7u &&
   read(manager+0x24,&source,4) && (!source || (source>=0x10000 && source<=0xfffff67fu));
 }
 bool Same(const NativeActorQualificationInput& actor,Ptr manager,Ptr source)const noexcept{
  Ptr nowManager=0,nowSource=0;return std::this_thread::get_id()==thread && Current(actor) && Observe(nowManager,nowSource) && nowManager==manager && nowSource==source;
 }
};
NativeRoleManagerReader::NativeRoleManagerReader(std::shared_ptr<State> state):state_(std::move(state)){}
std::unique_ptr<NativeRoleManagerReader> OpenNativeRoleManagerReader(NativeBuff38IdentityBlock read){
 if(!read){if(reinterpret_cast<Ptr>(GetModuleHandleW(nullptr))!=0x400000)return {};read=&Block;}
 if(!Profile(read))return {};return std::make_unique<NativeRoleManagerReader>(std::make_shared<NativeRoleManagerReader::State>(read));
}
NativeRoleManagerSnapshot NativeRoleManagerReader::Capture(const NativeActorQualificationInput& actor,Ptr skill,std::uint64_t revision,inventory::NativeAttributeSnapshotter& snapshots)const{
 if(!state_ || actor.actor<0x10000 || (!actor.actorLease && !actor.nativeCallBorrowed) || !actor.generation || !actor.flag || skill<0x10000 || !revision)return {};
 auto state=state_;if(std::this_thread::get_id()!=state->thread)return {Code::WrongThread};
 if(!Current(actor))return {Code::StaleContext};
 try{
  Ptr manager=0,source=0;if(!state->Observe(manager,source))return {Code::ReadFailed};
  NativeRoleManagerSnapshot result;result.actor=actor.actor;result.sourceSkill=skill;result.revision=revision;
  result.manager.manager=manager;result.manager.source=source;
  if(source){
   // Original013085B0 is LEA EAX,[ECX+30]; RET, not CItem +148.
   auto copied=snapshots.Capture(source+0x30);
   if(copied.code!=inventory::AttributeCaptureCode::Ready || !copied.snapshot)return {copied.code==inventory::AttributeCaptureCode::NativeFault?Code::NativeFault:Code::CopyFailed};
   result.manager.attributes=std::move(copied.snapshot);result.manager.attributesCaptured=true;
  }
  if(!state->Same(actor,manager,source))return {Code::ChangedDuringRead};
  result.manager.current=[state,actor,manager,source]{return state->Same(actor,manager,source);};
  result.code=Code::Ready;return result;
 }catch(...){return {Code::ReadFailed};}
}
bool BindNativeRoleManagerSnapshot(const NativeRoleManagerSnapshot& captured,NativeLevelViewInput& worn,NativeLevelViewInput& selected){
 if(captured.code!=Code::Ready || !captured.manager.current || !captured.manager.current())return false;
 for(const auto* view:{&worn,&selected})if(view->slots.actor!=captured.actor || view->role.actor!=captured.actor || view->slots.sourceSkill!=captured.sourceSkill || view->role.sourceSkill!=captured.sourceSkill || view->slots.revision!=captured.revision || view->role.revision!=captured.revision)return false;
 for(auto* view:{&worn,&selected}){view->role.manager=captured.manager;view->role.manager.parameterContext=view->role.parameters.native;}return true;
}
NativeBuff38SharedLevelInputResult CaptureAndBindNativeBuff38SharedLevelInputs(const NativeActorQualificationInput& actor,Ptr skill,std::uint64_t revision,
 const NativeActorLevelStateRowsReader& states,const NativeRoleManagerReader& managers,inventory::NativeAttributeSnapshotter& snapshots,NativeLevelViewInput& worn,NativeLevelViewInput& selected){
 NativeBuff38SharedLevelInputResult result;
 try{
  auto state=states.Capture(actor,skill,revision,snapshots);result.stateCode=state.code;if(state.code!=NativeActorLevelStateCode::Ready)return result;
  auto manager=managers.Capture(actor,skill,revision,snapshots);result.managerCode=manager.code;if(manager.code!=Code::Ready)return result;
  auto w=worn,m=selected;
  if(!BindNativeActorLevelStateRows(state,w,m) || !BindNativeRoleManagerSnapshot(manager,w,m))return result;
  worn=std::move(w);selected=std::move(m);result.ready=true;return result;
 }catch(...){return result;}
}
NativeLevelReadResult CaptureBuff38NativeLevels(const PreparationRequest& baseline,const NativeEquipmentAssembly& assembly,
 const NativeActorQualificationInput& actor,std::uint64_t roleEpoch,std::uint64_t readEpoch,NativeBuff38LevelServices& services,
 const NativeLevelViewInput& worn,const NativeLevelViewInput& selected){
 NativeLevelReadResult result;
 if(!roleEpoch || !readEpoch || baseline.actor!=actor.actor || !assembly.wornParameters.native)return result;
 auto w=worn,m=selected;
 const auto shared=CaptureAndBindNativeBuff38SharedLevelInputs(actor,baseline.sourceSkill,baseline.revision,services.states,services.managers,services.attributes,w,m);
 if(!shared.ready){
  if(shared.stateCode==NativeActorLevelStateCode::NativeFault || shared.managerCode==NativeRoleManagerReadCode::NativeFault)result.code=NativeLevelReadCode::NativeFault;
  return result;
 }
 const auto mode=actor.nativeCallBorrowed?services.modes.CaptureNativeCall(roleEpoch,readEpoch):services.modes.Capture(roleEpoch,readEpoch);if(!mode)return result;
 return CollectBuff38NativeLevels(baseline,assembly,services.skills,services.slots,services.roles,mode,services.finalizerCode,w,m);
}

}

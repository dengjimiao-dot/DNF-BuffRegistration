#include "../core/BuffSupportConfig.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeRoleCollector.h"
#include <atomic>
#include <cstring>
#include <new>
#include <thread>
namespace buffreg::client {
namespace {
struct Frame {
 NativeRoleInput input;NativeRoleProducerProgram program;std::unique_ptr<NativeRoleRows> writer;
 NativeRoleCapture result;const NativeRoleSource* source=nullptr;unsigned slot=32;bool replacing=false;
 Frame* previous=nullptr;Frame* next=nullptr;
};
thread_local Frame* invocation=nullptr;
bool Current(Frame& f)noexcept{try{return f.input.current && f.input.current();}catch(...){return false;}}
bool ManagerCurrent(const NativeRoleManagerView& manager)noexcept{try{return manager.current && manager.current();}catch(...){return false;}}
void Fail(Frame& f,const char* reason,bool unsafe=false)noexcept{
 if(f.result.code!=NativeRoleCaptureCode::Ready && !unsafe)return;
 f.result.code=unsafe?NativeRoleCaptureCode::NativeFault:f.slot<32 && f.replacing?NativeRoleCaptureCode::RetrySlot:NativeRoleCaptureCode::Rejected;f.result.failedSlot=f.slot;
 try{f.result.reason=reason;}catch(...){}
}
bool Valid(Frame& f)noexcept{if(f.result.code!=NativeRoleCaptureCode::Ready)return false;if(Current(f))return true;Fail(f,"Native role input epoch changed.");f.result.code=NativeRoleCaptureCode::Rejected;return false;}
Frame* ItemFrame(std::uintptr_t item)noexcept{auto f=invocation;if(!f)return nullptr;if(!f->source || f->source->item!=item){Fail(*f,"Native item callback identity mismatch.");return nullptr;}return f;}
std::uintptr_t __fastcall Owner(void* object,void*)noexcept{auto f=ItemFrame(reinterpret_cast<std::uintptr_t>(object));if(!f || !Valid(*f))return 0;try{auto owner=f->replacing?f->input.actor:f->input.calls->Owner(f->source->item);if(owner && owner!=f->input.actor){Fail(*f,"Original native item owner is not this actor.");return 0;}return owner;}catch(...){Fail(*f,"Native owner callback failed.",true);return 0;}}
std::uintptr_t __fastcall Base(void* object,void*)noexcept{auto f=ItemFrame(reinterpret_cast<std::uintptr_t>(object));if(!f || !Valid(*f))return 0;try{return f->replacing?f->source->base.address:f->input.calls->Base(f->source->item);}catch(...){Fail(*f,"Native base callback failed.",true);return 0;}}
std::uintptr_t __fastcall Instance(void* object,void*)noexcept{
 auto f=ItemFrame(reinterpret_cast<std::uintptr_t>(object));if(!f)return 0;
 // The original producer dereferences instance unconditionally. Even after a
 // clean failure return the owned instance snapshot, discard every output, and
 // let the native frame finish without fabricating a null/empty instance.
 if(!Valid(*f))return f->source->frozenInstance.address;
 try{if(f->input.calls->Instance(f->source->item)!=f->source->observedInstance)Fail(*f,"Held native instance identity changed.");}
 catch(...){Fail(*f,"Native instance callback failed.",true);}return f->source->frozenInstance.address;
}
std::uintptr_t __fastcall Set(void* object,void*)noexcept{
 auto f=ItemFrame(reinterpret_cast<std::uintptr_t>(object));if(!f || !Valid(*f))return 0;
 try{if(!f->input.parameters.native)return f->input.calls->WornSet(f->source->item);std::uintptr_t result=0;
  if(!ReadPreparedLevelSet(f->input.parameters,f->input.actor,f->input.sourceSkill,f->input.revision,f->slot,f->source->item,result)){Fail(*f,"No matching mixed-view set context.");return 0;}return result;
 }catch(...){Fail(*f,"Native set callback failed.",true);return 0;}
}
std::uintptr_t __fastcall Skill(void* actor,void*,unsigned id,unsigned flag)noexcept{
 auto f=invocation;if(!f || !Valid(*f))return 0;if(reinterpret_cast<std::uintptr_t>(actor)!=f->input.actor || flag!=1){Fail(*f,"Native skill lookup identity mismatch.");return 0;}return id==f->input.skill?f->input.workingSkill:0;
}
void __fastcall Tail(void* actor,void*)noexcept{auto f=invocation;if(!f || !Valid(*f))return;if(reinterpret_cast<std::uintptr_t>(actor)!=f->input.actor){Fail(*f,"Native tail actor mismatch.");return;}++f->result.tailCalls;}
void __fastcall Row(void* actor,void*,unsigned job,unsigned id,int amount)noexcept{
 auto f=invocation;if(!f || !Valid(*f))return;if(reinterpret_cast<std::uintptr_t>(actor)!=f->input.actor){Fail(*f,"Native row actor mismatch.");return;}if(id!=f->input.skill)return;
 try{const auto result=f->writer->Append(job,id,amount);if(result!=NativeRoleRowCode::Ready)Fail(*f,"Private native row transaction failed.",true);}catch(...){Fail(*f,"Private native row callback failed.",true);}
}
std::uintptr_t __fastcall ManagerAttribute(void* source,void*)noexcept{
 auto f=invocation;if(!f || !Valid(*f))return 0;
 if(f->slot!=32 || reinterpret_cast<std::uintptr_t>(source)!=f->input.manager.source){Fail(*f,"Native manager source identity mismatch.");return 0;}return f->input.manager.attributes.address;
}
class Calls final:public NativeRoleCalls {
 static std::uintptr_t Entry(std::uintptr_t object,unsigned slot){return reinterpret_cast<std::uintptr_t*>(*reinterpret_cast<std::uintptr_t*>(object))[slot/4];}
 static std::uintptr_t Get(std::uintptr_t object,unsigned slot){return reinterpret_cast<std::uintptr_t(__thiscall*)(void*)>(Entry(object,slot))(reinterpret_cast<void*>(object));}
public:
 std::uintptr_t RoleAt(std::uintptr_t actor,unsigned slot)override{return reinterpret_cast<std::uintptr_t(__thiscall*)(void*,unsigned)>(Entry(actor,0x724))(reinterpret_cast<void*>(actor),slot);}
 bool SpecialAllowed(std::uintptr_t actor)override{return reinterpret_cast<bool(__thiscall*)(void*)>(Entry(actor,0x96c))(reinterpret_cast<void*>(actor));}
 std::uintptr_t Owner(std::uintptr_t item)override{return Get(item,0x188);}
 std::uintptr_t Base(std::uintptr_t item)override{return Get(item,0x148);}
 std::uintptr_t Instance(std::uintptr_t item)override{return Get(item,0x150);}
 std::uintptr_t WornSet(std::uintptr_t item)override{return Get(item,0x1bc);}
 std::uintptr_t ManagerSource(std::uintptr_t manager)override{std::uintptr_t source=0;std::memcpy(&source,reinterpret_cast<void*>(manager+0x24),4);return source;}
};
bool Held(const NativeRoleSource& s,unsigned slot){return s.slot==slot && s.item && s.observedInstance && (s.itemLease || s.nativeCallBorrowed) && s.frozenInstance;}
void Run(Frame& f){
 auto& input=f.input;
 for(unsigned slot=0;slot<32 && Valid(f);++slot){f.slot=slot;f.replacing=input.replacements[slot].replace;f.source=nullptr;
  if(slot==24 && !input.calls->SpecialAllowed(input.actor))continue;
  const auto item=f.replacing?input.replacements[slot].source.item:input.calls->RoleAt(input.actor,slot);if(!item)continue;
  if(f.replacing)f.source=&input.replacements[slot].source;
  else for(const auto& original:input.originals)if(original.slot==slot && original.item==item){f.source=&original;break;}
  if(!f.source || !Held(*f.source,slot)){Fail(f,"Native source/instance has no matching lifetime guard.");break;}
  if(f.replacing){bool allowed=false;if(!ReadPreparedLevelCondition(input.parameters,input.actor,input.sourceSkill,input.revision,slot,item,allowed) || !allowed){Fail(f,"Registered source condition rejected; retry this slot as worn.");break;}}
  reinterpret_cast<void(__thiscall*)(void*)>(f.program.item)(reinterpret_cast<void*>(item));
 }
 f.source=nullptr;f.slot=32;f.replacing=false;if(!Valid(f))return;
 if((input.manager.current && !ManagerCurrent(input.manager)) || input.calls->ManagerSource(input.manager.manager)!=input.manager.source){Fail(f,"Native manager source changed.");return;}
 reinterpret_cast<void(__thiscall*)(void*,void*)>(f.program.manager)(reinterpret_cast<void*>(input.manager.manager),reinterpret_cast<void*>(input.actor));
 if(input.manager.current && !ManagerCurrent(input.manager))Fail(f,"Native manager source changed during collection.");
}
}
NativeRoleProducerBindings NativeRoleCallbackBindings()noexcept{return {reinterpret_cast<std::uintptr_t>(&Owner),reinterpret_cast<std::uintptr_t>(&Base),reinterpret_cast<std::uintptr_t>(&Instance),reinterpret_cast<std::uintptr_t>(&Set),reinterpret_cast<std::uintptr_t>(&Skill),reinterpret_cast<std::uintptr_t>(&Tail),reinterpret_cast<std::uintptr_t>(&Row),reinterpret_cast<std::uintptr_t>(&ManagerAttribute)};}
NativeRoleProducerProgram BuildBoundNativeRoleProducerProgram(const std::array<std::vector<unsigned char>,4>& seeds,std::uintptr_t preferred){return BuildNativeRoleProducerProgram(seeds,NativeRoleCallbackBindings(),preferred);}
std::shared_ptr<NativeRoleCalls> MakeWin32NativeRoleCalls(){return std::make_shared<Calls>();}
struct NativeRoleCollector::State {
 const std::thread::id owner=std::this_thread::get_id();NativeRoleProducerProgram program;NativeRoleRowProgram rowProgram;inventory::NativeAttributeSnapshotter& snapshots;
 Frame* quarantine=nullptr;std::atomic<std::size_t> active{0},count{0};std::atomic<bool> disabled{false},closed{false};
 State(NativeRoleProducerProgram p,NativeRoleRowProgram r,inventory::NativeAttributeSnapshotter& s):program(std::move(p)),rowProgram(std::move(r)),snapshots(s){if(!program || !rowProgram)disabled=true;}
 enum class Code {Returned,CppFailure,NativeFault};
 static void Scope(Frame* f){f->previous=invocation;__try{invocation=f;Run(*f);}__finally{invocation=f->previous;}}
 static Code InvokeCpp(Frame* f){try{Scope(f);return Code::Returned;}catch(...){return Code::CppFailure;}}
 static Code Invoke(Frame* f)noexcept{__try{return InvokeCpp(f);}__except(EXCEPTION_EXECUTE_HANDLER){return Code::NativeFault;}}
 void Quarantine(std::unique_ptr<Frame>& f)noexcept{disabled=true;f->next=quarantine;quarantine=f.release();++count;}
};
NativeRoleCollector::NativeRoleCollector(NativeRoleProducerProgram p,NativeRoleRowProgram r,inventory::NativeAttributeSnapshotter& s):state_(std::make_unique<State>(std::move(p),std::move(r),s)){}
NativeRoleCollector::~NativeRoleCollector(){Stop();}
NativeRoleCapture NativeRoleCollector::Capture(const NativeRoleInput& input){
 auto& s=*state_;if(std::this_thread::get_id()!=s.owner)return {NativeRoleCaptureCode::WrongThread};if(s.closed)return {NativeRoleCaptureCode::Closed};if(s.disabled)return {NativeRoleCaptureCode::Disabled};if(s.active.load())return {NativeRoleCaptureCode::Busy};
 struct Active {std::atomic<std::size_t>& c;explicit Active(std::atomic<std::size_t>& v):c(v){++c;}~Active(){--c;}} active(s.active);
 auto f=std::unique_ptr<Frame>(new(std::nothrow) Frame);if(!f)return {NativeRoleCaptureCode::AllocationFailed};
 try{f->input=input;f->program=s.program;f->writer=std::make_unique<NativeRoleRows>(s.rowProgram,s.snapshots);}catch(...){return {NativeRoleCaptureCode::AllocationFailed};}
 if(!RegistrationRoleSkillEnabled(input.job,input.grow,input.skill) || !input.actor || !input.sourceSkill || !input.workingSkill || !input.revision || (!input.actorLease && !input.nativeCallBorrowed) || !input.workingSkillLease || !input.inputsGuard || !input.calls || !Current(*f))return {};
 bool replaced=false;for(unsigned slot=0;slot<32;++slot)if(input.replacements[slot].replace){replaced=true;const auto& source=input.replacements[slot].source;if(!Held(source,slot) || !source.base)return {NativeRoleCaptureCode::RetrySlot,slot,0,"Registered native source/instance/base ownership is incomplete.",{}};}
 if((replaced || input.parameters.native) && !input.parameters.Matches(input.actor,input.sourceSkill,input.revision))return {NativeRoleCaptureCode::Rejected,32,0,"Mixed view parameter binding is unavailable.",{}};
 const auto& manager=input.manager;
 const bool borrowed=ManagerCurrent(manager);
 if(!manager.manager || (!manager.managerLease && !borrowed) || (manager.current && !borrowed) || manager.parameterContext!=input.parameters.native || (manager.source && ((!manager.sourceLease && !borrowed) || !manager.attributesCaptured || (manager.attributes.address && !manager.attributes))))return {NativeRoleCaptureCode::Rejected,32,0,"Manager native attributes are not owned by the same final view.",{}};
 const auto begun=f->writer->Begin();if(begun!=NativeRoleRowCode::Ready){if(begun==NativeRoleRowCode::NativeFault){s.Quarantine(f);return {NativeRoleCaptureCode::NativeFault};}return {NativeRoleCaptureCode::Rejected};}
 f->result.code=NativeRoleCaptureCode::Ready;const auto call=State::Invoke(f.get());
 if(call!=State::Code::Returned || f->result.code==NativeRoleCaptureCode::NativeFault){NativeRoleCapture result;result.code=call==State::Code::CppFailure?NativeRoleCaptureCode::CppFailure:NativeRoleCaptureCode::NativeFault;result.failedSlot=f->result.failedSlot<32?f->result.failedSlot:f->slot;result.tailCalls=f->result.tailCalls;result.reason=std::move(f->result.reason);s.Quarantine(f);return result;}
 if(!Current(*f)){f->result.code=NativeRoleCaptureCode::Rejected;f->result.reason="Role input changed before publication.";}
 if(f->result.code!=NativeRoleCaptureCode::Ready){auto result=std::move(f->result);if(!f->writer->Abort()){result.code=NativeRoleCaptureCode::NativeFault;s.Quarantine(f);}return result;}
 auto finished=f->writer->Finish();if(finished.code!=NativeRoleRowCode::Ready){s.Quarantine(f);return {NativeRoleCaptureCode::NativeFault};}
 f->result.rows=std::move(finished.rows);return std::move(f->result);
}
NativeRoleCapture NativeRoleCollector::CapturePrepared(const NativeRoleInput& input){
 if(std::this_thread::get_id()!=state_->owner)return {NativeRoleCaptureCode::WrongThread};
 if(state_->closed || state_->disabled)return Capture(input);
 NativeRoleInput prepared;try{prepared=input;}catch(...){return {NativeRoleCaptureCode::AllocationFailed};}
 prepared.replacements={};
 for(unsigned slot=0;slot<32;++slot){
  PreparedLevelEquipment source;if(!ReadPreparedLevelEquipment(prepared.parameters,prepared.actor,prepared.sourceSkill,prepared.revision,slot,source))return {NativeRoleCaptureCode::Rejected,32,0,"Final parameter context is unavailable for role source binding.",{}};
  if(!source.registered){
   if(source.item){
    // Preserve +724 semantics: another original getter may select a different
    // object for this numeric position. Never substitute the first cached row.
    if(!prepared.calls)return {NativeRoleCaptureCode::InvalidInput};
    const auto nativeItem=prepared.calls->RoleAt(prepared.actor,slot);if(!nativeItem)continue;
    if(!ReadPreparedLevelEquipment(prepared.parameters,prepared.actor,prepared.sourceSkill,prepared.revision,slot,source,nativeItem))return {NativeRoleCaptureCode::Rejected};
    if(!source.item)continue;
    NativeRoleSource worn{slot,source.item,source.observedInstance,source.itemLease,source.attributes,source.instance,source.nativeCallBorrowed};
    bool found=false;for(auto& original:prepared.originals)if(original.slot==slot){original=worn;found=true;break;}
    if(!found)prepared.originals.push_back(std::move(worn));
   }
   continue;
  }
  if(!source.item || !source.itemLease || !source.attributes || !source.observedInstance || !source.instance)return {NativeRoleCaptureCode::RetrySlot,slot,0,"Final prepared registration has incomplete source/instance/base ownership.",{}};
  prepared.replacements[slot]={true,{slot,source.item,source.observedInstance,source.itemLease,source.attributes,source.instance}};
 }
 return Capture(prepared);
}
bool NativeRoleCollector::Stop()noexcept{auto& s=*state_;if(std::this_thread::get_id()!=s.owner || s.disabled || s.active.load() || s.count.load())return false;s.program={};s.rowProgram={};s.closed=true;return true;}
NativeRoleCollectorInspection NativeRoleCollector::Diagnostic()const noexcept{const auto& s=*state_;return {s.active.load(),s.count.load(),s.disabled.load(),s.closed.load()};}
}

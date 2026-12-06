#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeSlotCollector.h"
#include <atomic>
#include <cstring>
#include <new>
#include <thread>
namespace buffreg::client {
namespace {
using inventory::NativeAttributeSnapshotter;using inventory::AttributeCaptureCode;
constexpr unsigned FrameBase=0xa0;
struct Context {NativeSlotProgram program;NativeSlotInput input;NativeAttributeSnapshotter* snapshots=nullptr;NativeSlotCapture captured;};
#pragma warning(push)
#pragma warning(disable:4324)
struct alignas(16) Block {std::array<unsigned char,FrameBase> native{};Context* context=nullptr;unsigned status=0;Context owned;Block* next=nullptr;};
#pragma warning(pop)
static_assert(offsetof(Block,context)==FrameBase && offsetof(Block,status)==FrameBase+4,"Native slot frame layout");
Block& From(void* frame){return *reinterpret_cast<Block*>(static_cast<unsigned char*>(frame)-FrameBase);}
unsigned Slot(Block& b){unsigned value=32;std::memcpy(&value,b.native.data()+FrameBase-0x1c,4);return value;}
bool Current(Context& c)noexcept{try{return c.input.current && c.input.current();}catch(...){return false;}}
void Fail(Block& b,const char* reason,bool unsafe=false)noexcept{
 const auto slot=Slot(b);b.status=static_cast<unsigned>(unsafe?NativeSlotCaptureCode::NativeFault:slot<32 && b.owned.input.replacements[slot].replace?NativeSlotCaptureCode::RetrySlot:NativeSlotCaptureCode::Rejected);
 b.owned.captured.failedSlot=slot;try{b.owned.captured.reason=reason;}catch(...){}
}
std::shared_ptr<const void> Hold(Context& c,unsigned slot,std::uintptr_t item){
 if(slot<32 && c.input.replacements[slot].replace && c.input.replacements[slot].held.item==item)return c.input.replacements[slot].held.lease;
 for(const auto& held:c.input.originals)if(held.item==item)return held.lease;return {};
}
bool Valid(Block& b){if(Current(b.owned))return true;Fail(b,"Native actor/read context changed before source completion.");b.status=static_cast<unsigned>(NativeSlotCaptureCode::Rejected);return false;}
std::uintptr_t __stdcall Main(void* frame,std::uintptr_t actor,unsigned slot)noexcept{
 auto& b=From(frame);try{auto& c=b.owned;if(!Valid(b))return 0;if(actor!=c.input.actor || slot>=32){Fail(b,"Native main getter identity mismatch.");return 0;}
  const auto& chosen=c.input.replacements[slot];auto item=chosen.replace?chosen.held.item:c.input.calls->MainAt(actor,slot);
  if(item && !Hold(c,slot,item) && !c.input.nativeCallBorrowed){Fail(b,"Original native main source has no held lifetime.");b.status=2;return 0;}return item;
 }catch(...){Fail(b,"Native main getter raised a C++ failure.",true);return 0;}
}
std::uintptr_t __stdcall Fallback(void* frame,std::uintptr_t actor,unsigned slot)noexcept{
 auto& b=From(frame);try{auto& c=b.owned;if(!Valid(b))return 0;if(actor!=c.input.actor || slot>=32){Fail(b,"Native fallback getter identity mismatch.");return 0;}
  if(c.input.replacements[slot].replace){Fail(b,"Registered native condition rejected this slot; retry with the original source.");return 0;}
  auto item=c.input.calls->FallbackAt(actor,slot);if(item && !Hold(c,slot,item) && !c.input.nativeCallBorrowed){Fail(b,"Original native fallback source has no held lifetime.");return 0;}return item;
 }catch(...){Fail(b,"Native fallback getter raised a C++ failure.",true);return 0;}
}
std::uintptr_t __stdcall Condition(void* frame,std::uintptr_t item)noexcept{
 auto& b=From(frame);try{if(!Valid(b))return 0;auto& c=b.owned;bool result=false;
  if(c.input.parameters.native){if(!ReadPreparedLevelCondition(c.input.parameters,c.input.actor,c.input.sourceSkill,c.input.revision,Slot(b),item,result)){Fail(b,"No matching prepared condition context.");return 0;}}
  else result=c.input.calls->Condition(item);return result?1:0;
 }catch(...){Fail(b,"Native condition raised a C++ failure.",true);return 0;}
}
std::uintptr_t __stdcall Base(void* frame,std::uintptr_t item)noexcept{
 auto& b=From(frame);try{if(!Valid(b))return 0;auto& c=b.owned;const auto slot=Slot(b);
  if(slot<32 && c.input.replacements[slot].replace){const auto& row=c.input.replacements[slot];if(row.held.item!=item || !row.base){Fail(b,"Registered base attribute ownership mismatch.");return 0;}return row.base.address;}
  return c.input.calls->Base(item);
 }catch(...){Fail(b,"Native base getter raised a C++ failure.",true);return 0;}
}
std::uintptr_t __stdcall Set(void* frame,std::uintptr_t item)noexcept{
 auto& b=From(frame);try{if(!Valid(b))return 0;auto& c=b.owned;if(!c.input.parameters.native)return c.input.calls->WornSet(item);
  std::uintptr_t result=0;if(!ReadPreparedLevelSet(c.input.parameters,c.input.actor,c.input.sourceSkill,c.input.revision,Slot(b),item,result)){Fail(b,"No matching final-view set cache; old worn cache is not a substitute.");return 0;}return result;
 }catch(...){Fail(b,"Native set getter raised a C++ failure.",true);return 0;}
}
std::uintptr_t __stdcall Extra(void* frame,std::uintptr_t item)noexcept{
 auto& b=From(frame);try{if(!Valid(b))return 0;auto result=b.owned.input.calls->Extra(b.owned.input.actor,item);
  if(result.code!=NativeSlotReadCode::Ready){Fail(b,"Native additional source context is unavailable.",result.code==NativeSlotReadCode::NativeFault);return 0;}return result.address;
 }catch(...){Fail(b,"Native additional getter raised a C++ failure.",true);return 0;}
}
void __stdcall Capture(void* frame,std::uintptr_t attribute)noexcept{
 auto& b=From(frame);try{if(!Valid(b) || !attribute)return;auto result=b.owned.snapshots->Capture(attribute);
  if(result.code!=AttributeCaptureCode::Ready || !result.snapshot){Fail(b,"Full native attribute capture failed.",result.code==AttributeCaptureCode::NativeFault);return;}
  b.owned.captured.sources.push_back(NativeLevelSource::Attribute(result.snapshot));
 }catch(...){Fail(b,"Native attribute capture raised a C++ failure.",true);}
}
void __stdcall Source3(void* frame)noexcept{
 auto& b=From(frame);try{if(!Valid(b))return;auto& c=b.owned;std::uintptr_t item=0;std::memcpy(&item,b.native.data()+FrameBase-0x10,4);const auto held=Hold(c,Slot(b),item);
  if(!held && !c.input.nativeCallBorrowed){Fail(b,"Source3 native input has no held lifetime.");return;}
  auto result=c.input.source3->Capture({item,c.input.actor,held,c.input.actorLease,c.input.nativeCallBorrowed});
  if(result.code!=inventory::Source3LevelCode::Ready){Fail(b,"Native source3 collection failed.",result.code==inventory::Source3LevelCode::NativeFault);return;}
  for(auto& source:result.sources)c.captured.sources.push_back(std::move(source));
 }catch(...){Fail(b,"Native source3 delegate raised a C++ failure.",true);}
}
struct Pages{void* base=nullptr;~Pages(){if(base)VirtualFree(base,0,MEM_RELEASE);}};
class Calls final:public NativeSlotCalls {
 static std::uintptr_t Entry(std::uintptr_t p,unsigned offset){return reinterpret_cast<std::uintptr_t*>(*reinterpret_cast<std::uintptr_t*>(p))[offset/4];}
 static std::uintptr_t Get(std::uintptr_t p,unsigned offset){return reinterpret_cast<std::uintptr_t(__thiscall*)(void*)>(Entry(p,offset))(reinterpret_cast<void*>(p));}
public:
 std::uintptr_t MainAt(std::uintptr_t actor,unsigned slot)override{return reinterpret_cast<std::uintptr_t(__thiscall*)(void*,unsigned)>(Entry(actor,0xa58))(reinterpret_cast<void*>(actor),slot);}
 std::uintptr_t FallbackAt(std::uintptr_t actor,unsigned slot)override{return reinterpret_cast<std::uintptr_t(__thiscall*)(void*,unsigned)>(Entry(actor,0x72c))(reinterpret_cast<void*>(actor),slot);}
 bool Condition(std::uintptr_t item)override{return reinterpret_cast<bool(__thiscall*)(void*)>(Entry(item,0x158))(reinterpret_cast<void*>(item));}
 std::uintptr_t Base(std::uintptr_t item)override{return Get(item,0x148);}
 std::uintptr_t WornSet(std::uintptr_t item)override{return Get(item,0x1bc);}
 NativeSlotRead Extra(std::uintptr_t actor,std::uintptr_t item)override{
  auto data=reinterpret_cast<const unsigned char*>(item);std::uintptr_t begin=0,end=0,owner=0;std::memcpy(&begin,data+0x10e4,4);std::memcpy(&end,data+0x10e8,4);if(begin==end)return {NativeSlotReadCode::Ready,0};
  std::memcpy(&owner,data+0x1108,4);if(!owner)std::memcpy(&owner,reinterpret_cast<const void*>(0x3b3dfb8),4);
  if(owner!=actor)return {};return {NativeSlotReadCode::Ready,reinterpret_cast<std::uintptr_t(__thiscall*)(void*)>(0x1685650)(reinterpret_cast<void*>(item))};
 }
};
}
std::shared_ptr<NativeSlotCalls> MakeWin32NativeSlotCalls(){return std::make_shared<Calls>();}
NativeSlotLevelBindings NativeSlotCallbackBindings()noexcept{return {reinterpret_cast<std::uintptr_t>(&Main),reinterpret_cast<std::uintptr_t>(&Fallback),reinterpret_cast<std::uintptr_t>(&Condition),reinterpret_cast<std::uintptr_t>(&Base),reinterpret_cast<std::uintptr_t>(&Set),reinterpret_cast<std::uintptr_t>(&Extra),reinterpret_cast<std::uintptr_t>(&Source3),reinterpret_cast<std::uintptr_t>(&Capture)};}
NativeSlotProgram BuildNativeSlotProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred){
 if(preferred && (preferred<0x10000 || (preferred&0xffff) || preferred>0xfff00000u))return {};
 auto pages=std::make_shared<Pages>();pages->base=VirtualAlloc(reinterpret_cast<void*>(preferred),0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!pages->base)return {};
 const auto base=reinterpret_cast<std::uintptr_t>(pages->base);auto image=BuildNativeSlotLevelImage(original,base,NativeSlotCallbackBindings());if(image.code!=NativeSlotLevelImageCode::Ready)return {};
 std::memcpy(pages->base,image.bytes.data(),image.bytes.size());DWORD old=0;if(!VirtualProtect(pages->base,0x1000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),pages->base,0x1000))return {};return {base,pages};
}
struct NativeSlotCollector::State {
 const std::thread::id owner=std::this_thread::get_id();NativeSlotProgram program;NativeAttributeSnapshotter& snapshots;Block* quarantine=nullptr;
 std::atomic<std::size_t> count{0},active{0};std::atomic<bool> disabled{false},closed{false};
 State(NativeSlotProgram p,NativeAttributeSnapshotter& s):program(std::move(p)),snapshots(s){if(!program)disabled=true;}
 enum class CallCode{Returned,CppFailure,NativeFault};
 static CallCode InvokeCpp(Block* b){try{b->status=reinterpret_cast<unsigned(__cdecl*)(void*)>(b->owned.program.entry)(&b->context);return CallCode::Returned;}catch(...){return CallCode::CppFailure;}}
 static CallCode Invoke(Block* b)noexcept{__try{return InvokeCpp(b);}__except(EXCEPTION_EXECUTE_HANDLER){return CallCode::NativeFault;}}
 void Quarantine(std::unique_ptr<Block>& b)noexcept{disabled=true;b->next=quarantine;quarantine=b.release();++count;}
};
NativeSlotCollector::NativeSlotCollector(NativeSlotProgram p,NativeAttributeSnapshotter& s):state_(std::make_unique<State>(std::move(p),s)){}
NativeSlotCollector::~NativeSlotCollector(){Stop();}
NativeSlotCapture NativeSlotCollector::Capture(const NativeSlotInput& input){
 auto& s=*state_;if(std::this_thread::get_id()!=s.owner)return {NativeSlotCaptureCode::WrongThread};if(s.closed)return {NativeSlotCaptureCode::Closed};if(s.disabled)return {NativeSlotCaptureCode::Disabled};
 struct Active{std::atomic<std::size_t>& c;explicit Active(std::atomic<std::size_t>& v):c(v){++c;}~Active(){--c;}} active(s.active);
 auto b=std::unique_ptr<Block>(new(std::nothrow) Block);if(!b)return {NativeSlotCaptureCode::AllocationFailed};b->context=&b->owned;b->owned.program=s.program;b->owned.snapshots=&s.snapshots;
 try{b->owned.input=input;}catch(...){return {NativeSlotCaptureCode::AllocationFailed};}
 if(!input.actor || !input.sourceSkill || !input.revision || (!input.actorLease && !input.nativeCallBorrowed) || !input.calls || !input.source3 || !Current(b->owned))return {};
 bool selected=false;for(unsigned slot=0;slot<32;++slot)if(input.replacements[slot].replace){selected=true;const auto& row=input.replacements[slot];if(!row.held.item || !row.held.lease || !row.base)return {NativeSlotCaptureCode::RetrySlot,slot,"Registered native source/base ownership is incomplete.",{}};}
 if(selected && !input.parameters.Matches(input.actor,input.sourceSkill,input.revision))return {NativeSlotCaptureCode::Rejected,32,"Selected view has no matching native cache binding.",{}};
 std::memcpy(b->native.data()+FrameBase-0x14,&input.actor,4);
 const auto call=State::Invoke(b.get());
 if(call!=State::CallCode::Returned || b->status==3 || b->status>3){NativeSlotCapture result;result.failedSlot=b->owned.captured.failedSlot;result.reason=std::move(b->owned.captured.reason);result.code=call==State::CallCode::CppFailure?NativeSlotCaptureCode::ProviderFailure:NativeSlotCaptureCode::NativeFault;s.Quarantine(b);return result;}
 auto result=std::move(b->owned.captured);result.code=static_cast<NativeSlotCaptureCode>(b->status);if(result.code!=NativeSlotCaptureCode::Ready)result.sources.clear();else if(!Current(b->owned)){result.code=NativeSlotCaptureCode::Rejected;result.reason="Native context changed after source collection.";result.sources.clear();}return result;
}
NativeSlotCapture NativeSlotCollector::CapturePrepared(const NativeSlotInput& input){
 if(std::this_thread::get_id()!=state_->owner)return {NativeSlotCaptureCode::WrongThread};
 if(state_->closed || state_->disabled)return Capture(input);
 NativeSlotInput prepared;try{prepared=input;}catch(...){return {NativeSlotCaptureCode::AllocationFailed};}
 prepared.replacements={};
 for(unsigned slot=0;slot<32;++slot){
  PreparedLevelEquipment source;if(!ReadPreparedLevelEquipment(prepared.parameters,prepared.actor,prepared.sourceSkill,prepared.revision,slot,source))return {NativeSlotCaptureCode::Rejected,32,"Final parameter context is unavailable for slot source binding.",{}};
  if(!source.registered)continue;
  if(!source.item || !source.itemLease || !source.attributes)return {NativeSlotCaptureCode::RetrySlot,slot,"Final prepared registration has incomplete source/base ownership.",{}};
  prepared.replacements[slot]={true,{source.item,source.itemLease},source.attributes};
 }
 return Capture(prepared);
}
bool NativeSlotCollector::Stop()noexcept{auto& s=*state_;if(std::this_thread::get_id()!=s.owner || s.disabled || s.count.load() || s.active.load())return false;s.closed=true;s.program={};return true;}
NativeSlotCollectorInspection NativeSlotCollector::Diagnostic()const noexcept{const auto& s=*state_;return {s.count.load(),s.active.load(),s.disabled.load(),s.closed.load()};}
}

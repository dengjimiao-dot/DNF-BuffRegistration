#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include "A21RegistrationWindow.h"
#include "NativeWindowAbi.h"
#include "NativeUiSignatures.h"
#include "NativeDropRelease.h"
#include "NativeDropSignatures.h"
namespace buffreg::client::ui {
namespace {
// Original consumer declaration from the public ABI shape, not a copied SDK header.
using Factory=void*(__cdecl*)(int,void*,void*);
struct HostV1 {
 DWORD size=sizeof(HostV1),version=0;
 BOOL(*mount)(LPCWSTR,LPCWSTR,DWORD)=nullptr;BOOL(*unmount)(LPCWSTR)=nullptr;
 BOOL(*reserve)(LPCWSTR,DWORD,int,int*)=nullptr;BOOL(*release)(LPCWSTR)=nullptr;
 BOOL(*registerFactory)(LPCWSTR,Factory,void*)=nullptr;BOOL(*unregisterFactory)(LPCWSTR)=nullptr;
 void(*unused[5])()={};
};
static_assert(sizeof(void*)==4&&sizeof(HostV1)==52,"A21 Win32 host ABI only");
constexpr wchar_t Owner[]=L"CodexBuffRegistration38",VirtualLayout[]=L"ui/buffregistration38.xui";
constexpr std::uintptr_t WindowVt=0x032F9D2C,EventVt=0x032F9D24,ItemVt=0x031F5864,TextVt=0x0360C02C;
struct State {
 HostV1 host;WindowCallbacks callbacks;WindowDiagnostic diagnostic;
 DWORD thread=0;bool activated=false,enabled=false,poisoned=false,wasOpen=false;
 std::uint64_t displayedSession=0;
 int id=-1;void* events[1]={};std::array<std::uintptr_t,58> windowTable{};
};
State state;
using Allocate=void*(__cdecl*)(std::size_t);
using StringCtor=void*(__thiscall*)(void*,const wchar_t*);
using SetText=void(__thiscall*)(void*,const wchar_t*);
using SetVisible=int(__thiscall*)(void*,bool);
using WindowCtor=void*(__thiscall*)(void*,void*,int,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t);
using Open=void*(__thiscall*)(void*,int,int,int);
using Close=int(__thiscall*)(void*,int,int,int);
using Lookup=void*(__thiscall*)(void*,void*,int);
using Unary=void(__thiscall*)(void*);
using ItemSet=int(__thiscall*)(void*,int);
using Rebuild=int(__thiscall*)(void*,int);
struct SharedControl {void* object=nullptr;void* block=nullptr;};
WindowStatus Status(WindowStatus status,int stage=0,int control=0){state.diagnostic={status,stage,control,state.id};return status;}
bool UiThread(){return state.thread&&state.thread==GetCurrentThreadId();}
void Poison(int stage,int control=0){state.poisoned=true;state.enabled=false;state.callbacks={};Status(WindowStatus::NativeFailure,stage,control);}
bool Compatible() noexcept {
 __try {
  if(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x00400000)return false;
  for(const auto& sig:UiByteSignatures)if(std::memcmp(reinterpret_cast<const void*>(sig.address),sig.bytes,sizeof(sig.bytes)))return false;
  for(const auto& sig:DropByteSignatures)if(std::memcmp(reinterpret_cast<const void*>(sig.address),sig.bytes,sig.size))return false;
  if(std::memcmp(reinterpret_cast<const void*>(WindowVt-4),RegistrationWindowTable.data(),sizeof(RegistrationWindowTable)))return false;
  if(*reinterpret_cast<const std::uintptr_t*>(WindowVt)==0)return false;
  const auto stub=*reinterpret_cast<const unsigned char* const*>(EventVt);
  const unsigned char expected[]={0x33,0xc0,0xc2,0x10,0x00};
  if(!stub||std::memcmp(stub,expected,sizeof(expected)))return false;
  const auto open=*reinterpret_cast<const unsigned char*>(0x02304C70);
  return open==0x55||open==0xe9;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool BindHost(HostV1& api){
 const auto host=GetModuleHandleW(L"GameNative.dll");if(!host)return false;
 auto entry=GetProcAddress(host,"ClientPatchGetGameNativeApi");if(!entry)return false;
 using Getter=BOOL(*)(DWORD,HostV1*);Getter getter=nullptr;static_assert(sizeof(getter)==sizeof(entry));std::memcpy(&getter,&entry,sizeof(getter));
 api={};api.size=sizeof(api);
 return getter(1,&api)&&api.size==sizeof(api)&&api.version==1&&api.mount&&api.unmount&&api.reserve&&api.release&&api.registerFactory&&api.unregisterFactory;
}
void* Manager() noexcept {
 __try{return *reinterpret_cast<void**>(0x03A5C9B8);}__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
// Query only the active vector each time; never remember an unowned window pointer.
// 02301820 proves this vector is at manager+0xFC+20*id, begin/end at +4/+8.
void* ActiveWindow() noexcept {
 if(!state.activated||state.id<0||state.id>838)return nullptr;
 __try {
  auto manager=static_cast<unsigned char*>(Manager());if(!manager)return nullptr;
  auto vector=reinterpret_cast<std::uintptr_t*>(manager+0xfc+20*state.id);
  const auto begin=vector[1],end=vector[2];if(!begin||end!=begin+sizeof(void*)||(begin&3))return nullptr;
  auto window=*reinterpret_cast<void**>(begin);if(!window||*reinterpret_cast<std::uintptr_t*>(window)!=reinterpret_cast<std::uintptr_t>(state.windowTable.data()+1))return nullptr;
  if(*reinterpret_cast<void***>(static_cast<unsigned char*>(window)+0x17c)!=state.events)return nullptr;
  return window;
 }__except(EXCEPTION_EXECUTE_HANDLER){Poison(10);return nullptr;}
}
bool DropControl(SharedControl& ref) noexcept {
 void* block=ref.block;ref={};if(!block)return true;
 __try {
  auto fields=static_cast<unsigned char*>(block);
  if(InterlockedDecrement(reinterpret_cast<volatile LONG*>(fields+4))==0){
   auto table=*reinterpret_cast<Unary**>(block);table[0](block);
   if(InterlockedDecrement(reinterpret_cast<volatile LONG*>(fields+8))==0)table[1](block);
  }
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool ItemIcon(void* window,int id,std::uint32_t item) noexcept {
 SharedControl ref;bool success=false;
 __try {
  reinterpret_cast<Lookup>(0x01A26BB0)(window,&ref,id);
  auto control=static_cast<unsigned char*>(ref.object);
  if(control&&*reinterpret_cast<std::uintptr_t*>(control)==ItemVt&&(*reinterpret_cast<std::uintptr_t**>(control))[9]==0x00EF4060){
   // Template 0 is a coin icon in this client. Empty registration slots
   // retain their visible background target while hiding only the item preview.
   if(item && *reinterpret_cast<std::uint32_t*>(control+0x350)!=item){reinterpret_cast<ItemSet>(0x00EF35D0)(control,static_cast<int>(item));reinterpret_cast<Rebuild>(0x00EF3E20)(control,0);}
   reinterpret_cast<SetVisible>((*reinterpret_cast<std::uintptr_t**>(control))[2])(control,item!=0);
   success=true;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){success=false;}
 return DropControl(ref)&&success;
}
const wchar_t* NativeChars(const std::uint32_t* value){return value[6]<8?reinterpret_cast<const wchar_t*>(value+1):reinterpret_cast<const wchar_t*>(value[1]);}
bool Text(void* window,int id,const wchar_t* text,unsigned size) noexcept {
 SharedControl ref;bool success=false;
 __try {
  reinterpret_cast<Lookup>(0x01A26BB0)(window,&ref,id);auto control=static_cast<unsigned char*>(ref.object);
  if(control&&*reinterpret_cast<std::uintptr_t*>(control)==TextVt&&(*reinterpret_cast<std::uintptr_t**>(control))[9]==0x023FA450&&(*reinterpret_cast<std::uintptr_t**>(control))[13]==0x027C9200){
   // CNUIControlText owns its actual display string at +370. The native
   // setter updates it; +110 belongs to the base control, not the caption.
   const auto value=reinterpret_cast<const std::uint32_t*>(control+0x370);
   if(value[5]!=size||std::memcmp(NativeChars(value),text,size*sizeof(wchar_t))){
    reinterpret_cast<SetText>(0x027EEC70)(control,text);
    reinterpret_cast<Unary>(0x027C9200)(control);
   }
   success=true;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){success=false;}
 return DropControl(ref)&&success;
}
std::wstring Wide(const std::string& text){
 if(text.size()>2048)throw 1;
 if(text.empty())return {};
 const auto count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0);if(!count)throw 1;
 std::wstring result(static_cast<std::size_t>(count),L'\0');if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),result.data(),count))throw 1;
 return result;
}
bool ControlVisible(void* window,int id,bool visible) noexcept {
 SharedControl ref;bool success=false;
 __try{reinterpret_cast<Lookup>(0x01A26BB0)(window,&ref,id);if(ref.object){auto table=*reinterpret_cast<std::uintptr_t**>(ref.object);reinterpret_cast<SetVisible>(table[2])(ref.object,visible);success=true;}}
 __except(EXCEPTION_EXECUTE_HANDLER){success=false;}
 return DropControl(ref)&&success;
}
void Paint(){
 PanelFrame frame;if(!state.callbacks.copyFrame||!state.callbacks.copyFrame(state.callbacks.context,&frame))return;
 for(int i=0;i<buffreg::ui::SlotCount;++i){
  const auto& cell=frame.cells[static_cast<std::size_t>(i)];if(cell.controlId!=buffreg::ui::FirstItem+i||cell.templateId>static_cast<std::uint32_t>(std::numeric_limits<int>::max())){Poison(22,cell.controlId);return;}
  auto window=ActiveWindow();if(!window)return;
  const auto label=Wide(cell.label),status=Wide(cell.stateText);
  if(!ItemIcon(window,cell.controlId,cell.templateId)||!Text(window,buffreg::ui::FirstLabel+i,label.c_str(),static_cast<unsigned>(label.size()))||!Text(window,buffreg::ui::FirstState+i,status.c_str(),static_cast<unsigned>(status.size()))){Poison(23,cell.controlId);return;}
 }
 if(auto window=ActiveWindow()){
  for(int i=0;i<buffreg::ui::SkillControlCount;++i){
   const auto id=buffreg::ui::FirstSkill+i;const PanelSkill* visible=nullptr;
   for(const auto& skill:frame.skills)if(skill.controlId==id){visible=&skill;break;}
   if(!ControlVisible(window,id,visible!=nullptr)||!ControlVisible(window,5100+i,visible!=nullptr)){Poison(24,id);return;}
   if(visible){const auto mark=Wide(visible->selected?"[选中]":"");if(!Text(window,5100+i,mark.c_str(),static_cast<unsigned>(mark.size()))){Poison(24,id);return;}}
  }
  const auto caption=Wide(frame.skillName);
  if(!Text(window,buffreg::ui::SkillCaption,caption.c_str(),static_cast<unsigned>(caption.size()))){Poison(24,buffreg::ui::SkillCaption);return;}
  const auto text=Wide(frame.statusText.empty()?buffreg::ui::Instructions:frame.statusText);if(!Text(window,buffreg::ui::Help,text.c_str(),static_cast<unsigned>(text.size())))Poison(24,buffreg::ui::Help);else state.displayedSession=frame.session;}
}
int __fastcall ControlEvent(void* receiver,void*,int controlId,int type,int,int){
 if(!state.enabled||!UiThread()||type!=13)return 0;
 // The event receiver is the native subobject, not a persistent pointer cache.
 if(static_cast<unsigned char*>(receiver)-0x17c!=ActiveWindow())return 0;
 const auto action=state.callbacks.postControlEvent;if(!action)return 0;
 try{action(state.callbacks.context,buffreg::ui::NormalizeRegistrationControl(controlId),type,state.displayedSession);}catch(...){Poison(30,controlId);}
 return 0;
}
// This release hook belongs only to newly-created registration windows. No
// global/native shared vtable is modified. The original caller owns drag cleanup.
struct ReleaseContext {void* window=nullptr;bool consumed=false;};
bool Dragging(void*){return *reinterpret_cast<const unsigned*>(0x03BAB318)==2;}
bool ReleaseHit(void* control){return control&&reinterpret_cast<bool(__thiscall*)(void*)>(0x027DCD70)(control);}
int ReleaseTarget(void* window){
 for(int i=0;i<buffreg::ui::SlotCount;++i){
  SharedControl ref;reinterpret_cast<Lookup>(0x01A26BB0)(window,&ref,buffreg::ui::FirstItem+i);
  const bool hit=ReleaseHit(ref.object);const bool item=ref.object&&*static_cast<std::uintptr_t*>(ref.object)==ItemVt;
  if(!DropControl(ref)){Poison(50);return hit?0:-1;}if(hit)return item?buffreg::ui::FirstItem+i:0;
  SharedControl background;reinterpret_cast<Lookup>(0x01A26BB0)(window,&background,buffreg::ui::FirstBackground+i);
  const bool emptyHit=ReleaseHit(background.object);if(!DropControl(background)){Poison(50,buffreg::ui::FirstBackground+i);return emptyHit?0:-1;}
  if(emptyHit)return buffreg::ui::FirstItem+i;
 }
 const std::array<int,6> extras={20,21,22,23,25,26};
 for(int i=0;i<2*buffreg::ui::SlotCount+static_cast<int>(extras.size());++i){
  const int id=i<buffreg::ui::SlotCount?buffreg::ui::FirstLabel+i:i<2*buffreg::ui::SlotCount?buffreg::ui::FirstState+i-buffreg::ui::SlotCount:extras[static_cast<std::size_t>(i-2*buffreg::ui::SlotCount)];
  SharedControl ref;reinterpret_cast<Lookup>(0x01A26BB0)(window,&ref,id);const bool hit=ReleaseHit(ref.object);
  if(!DropControl(ref)){Poison(50,id);return hit?0:-1;}if(hit)return 0;
 }
 SharedControl root;reinterpret_cast<void*(__thiscall*)(void*,SharedControl*)>(0x010C9E30)(window,&root);
 const bool hit=ReleaseHit(root.object);if(!DropControl(root))Poison(50);return hit?0:-1;
}
int HitRelease(void* value){auto& context=*static_cast<ReleaseContext*>(value);const auto hit=ReleaseTarget(context.window);context.consumed=hit>=0;return hit;}
bool PostRelease(void* value,int id){
 const auto& context=*static_cast<ReleaseContext*>(value);
 // Recheck after releasing native control references and before the external call.
 if(!state.enabled||ActiveWindow()!=context.window||!state.callbacks.postNativeDrop){Status(WindowStatus::ControlUnavailable,51,id);return false;}
 const auto accepted=state.callbacks.postNativeDrop(state.callbacks.context,id,state.displayedSession);Status(accepted?WindowStatus::Ready:WindowStatus::ControlUnavailable,54,id);return accepted;
}
bool ReleaseCpp(ReleaseContext& context){
 if(!state.enabled||!UiThread()||!context.window||ActiveWindow()!=context.window)return false;
 const auto result=HandleDropRelease({&context,Dragging,HitRelease,PostRelease});
 if(result.fault)Poison(52,result.controlId);
 return result.consumed;
}
bool __fastcall Release(void* window,void*)noexcept{
 ReleaseContext context{window,false};
 __try{return ReleaseCpp(context);}__except(EXCEPTION_EXECUTE_HANDLER){Poison(53);return context.consumed;}
}
std::array<std::uintptr_t,58> ReleaseTable(){auto table=RegistrationWindowTable;table[1+0x34/4]=reinterpret_cast<std::uintptr_t>(&Release);return table;}
void* __cdecl Build(void* manager,int id){
 auto window=static_cast<unsigned char*>(reinterpret_cast<Allocate>(0x027C42E0)(0x1a8));if(!window)return nullptr;
 std::uint32_t path[8]={};reinterpret_cast<StringCtor>(0x0042B800)(path,VirtualLayout);
 reinterpret_cast<WindowCtor>(0x01A26E80)(window,manager,id,path[0],path[1],path[2],path[3],path[4],path[5],path[6],path[7]);
 // WindowCtor consumes the by-value native string (ret 0x28); never destroy path again.
 if(*reinterpret_cast<std::uintptr_t*>(window)!=WindowVt||*reinterpret_cast<std::uintptr_t*>(window+0x17c)!=EventVt)return nullptr;
 *reinterpret_cast<void***>(window+0x17c)=state.events;
 *reinterpret_cast<const std::uintptr_t**>(window)=state.windowTable.data()+1;return window;
}
void* __cdecl FactoryEntry(int id,void* manager,void* context){
 if(context!=&state||id!=state.id||!state.enabled||!UiThread()||state.poisoned)return nullptr;
 bool fault=false;void* window=GuardedWindowBuild(Build,manager,id,fault);if(fault||!window)Poison(40);else{state.wasOpen=true;state.displayedSession=0;}return window;
}
void NativeClose() noexcept {
 __try{if(auto manager=Manager())reinterpret_cast<Close>(0x02304790)(manager,state.id,-1,0);}
 __except(EXCEPTION_EXECUTE_HANDLER){Poison(41);}
}
void NativeOpen() noexcept {
 __try{if(auto manager=Manager())reinterpret_cast<Open>(0x02304C70)(manager,state.id,0,0);}
 __except(EXCEPTION_EXECUTE_HANDLER){Poison(42);}
}
}
WindowStatus StartRegistrationWindow(WindowCallbacks callbacks,const wchar_t* disk){
 if(!Compatible())return Status(WindowStatus::UnsupportedClient);
 if(state.activated)return state.enabled&&UiThread()?WindowStatus::Ready:state.diagnostic.status;
 if(!callbacks.postControlEvent||!callbacks.copyFrame)return Status(WindowStatus::FactoryRejected,1);
 WIN32_FILE_ATTRIBUTE_DATA info{};if(!disk||!GetFileAttributesExW(disk,GetFileExInfoStandard,&info)||(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||info.nFileSizeHigh||!info.nFileSizeLow||info.nFileSizeLow>16*1024*1024)return Status(WindowStatus::LayoutMissing);
 if(!BindHost(state.host))return Status(WindowStatus::HostUnavailable);
 if(!state.host.mount(VirtualLayout,disk,1))return Status(WindowStatus::ResourceFailure);
 if(!state.host.reserve(Owner,1,834,&state.id)&&!state.host.reserve(Owner,1,837,&state.id)){state.host.unmount(VirtualLayout);return Status(WindowStatus::WindowIdUnavailable);}
 if(state.id!=835&&state.id!=836&&state.id!=838){state.host.release(Owner);state.host.unmount(VirtualLayout);state.id=-1;return Status(WindowStatus::WindowIdUnavailable);}
 HMODULE self=nullptr;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&StartRegistrationWindow),&self)){
  state.host.release(Owner);state.host.unmount(VirtualLayout);return Status(WindowStatus::FactoryRejected,2);
 }
 state.windowTable=ReleaseTable();
 state.thread=GetCurrentThreadId();state.callbacks=callbacks;state.events[0]=reinterpret_cast<void*>(&ControlEvent);state.enabled=true;
 if(!state.host.registerFactory(Owner,FactoryEntry,&state)){state.enabled=false;state.callbacks={};state.host.release(Owner);state.host.unmount(VirtualLayout);return Status(WindowStatus::FactoryRejected,3);}
 state.activated=true;return Status(WindowStatus::Ready);
}
bool RegistrationWindowOpen() noexcept{return state.enabled&&UiThread()&&ActiveWindow()!=nullptr;}
void ToggleRegistrationWindow() noexcept{
 if(!state.enabled||!UiThread())return;
 if(ActiveWindow())NativeClose();else NativeOpen();
}
void TickRegistrationWindow() noexcept{
 if(!state.enabled||!UiThread())return;
 const bool open=ActiveWindow()!=nullptr;
 if(state.wasOpen&&!open){try{state.callbacks.postControlEvent(state.callbacks.context,0,-1,state.displayedSession);}catch(...){Poison(31);return;}}
 state.wasOpen=open;if(!open)return;
 try{Paint();}catch(...){Poison(25);}
}
void DisableRegistrationWindow() noexcept {
 if(!state.activated||!UiThread())return;
 state.enabled=false;state.callbacks={};state.displayedSession=0;NativeClose();state.wasOpen=false;
 if(!state.poisoned)Status(WindowStatus::DisabledRestartRequired);
 // Keep native cached windows' event targets and resource/ID valid until normal exit.
}
WindowDiagnostic RegistrationWindowDiagnostic() noexcept{return state.diagnostic;}
}
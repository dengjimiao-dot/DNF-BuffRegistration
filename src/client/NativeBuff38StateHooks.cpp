#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cstring>
#include "NativeBuff38StateHooks.h"
#include "Detour.h"
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;
Detour enteredHook,leavingHook,leftHook;
std::atomic<bool> enabled{false};volatile LONG inflight=0;
NativeBuff38StateCallback callback=nullptr;
Ptr enteredResume=0x1882279,leavingResume=0x187fe86,leftResume=0x187fede;
struct Registers {Ptr edi,esi,ebp,oldEsp,ebx,edx,ecx,eax,flags;};
void __cdecl Observe(unsigned phase,const Registers* registers)noexcept{
 if(!enabled.load(std::memory_order_acquire))return;
 InterlockedIncrement(&inflight);
 __try{if(enabled.load(std::memory_order_acquire) && callback)callback(static_cast<NativeBuff38StatePhase>(phase),registers->esi,phase<2?registers->ebx:0);}
 __except(EXCEPTION_EXECUTE_HANDLER){enabled.store(false,std::memory_order_release);}
 InterlockedDecrement(&inflight);
}
__declspec(naked) void Entered(){__asm {
 pushfd
 pushad
 mov edx,esp
 sub esp,220h
 and esp,0fffffff0h
 mov [esp+200h],edx
 fxsave [esp]
 cld
 push edx
 push 0
 call Observe
 add esp,8
 fxrstor [esp]
 mov esp,[esp+200h]
 popad
 popfd
 mov eax,[ebx+4]
 mov ecx,[ebx+8]
 jmp dword ptr[enteredResume]
}}
__declspec(naked) void Leaving(){__asm {
 pushfd
 pushad
 mov edx,esp
 sub esp,220h
 and esp,0fffffff0h
 mov [esp+200h],edx
 fxsave [esp]
 cld
 push edx
 push 1
 call Observe
 add esp,8
 fxrstor [esp]
 mov esp,[esp+200h]
 popad
 popfd
 mov eax,[esi+59a8h]
 jmp dword ptr[leavingResume]
}}
__declspec(naked) void Left(){__asm {
 pushfd
 pushad
 mov edx,esp
 sub esp,220h
 and esp,0fffffff0h
 mov [esp+200h],edx
 fxsave [esp]
 cld
 push edx
 push 2
 call Observe
 add esp,8
 fxrstor [esp]
 mov esp,[esp+200h]
 popad
 popfd
 lea edi,[esi+59bch]
 jmp dword ptr[leftResume]
}}
bool Compatible()noexcept{
 const unsigned char enter[]{0x8b,0x43,4,0x8b,0x4b,8},leave[]{0x8b,0x86,0xa8,0x59,0,0},left[]{0x8d,0xbe,0xbc,0x59,0,0};
 __try{return reinterpret_cast<Ptr>(GetModuleHandleW(nullptr))==0x400000 && IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE) &&
  !std::memcmp(reinterpret_cast<const void*>(0x1882273),enter,6) && !std::memcmp(reinterpret_cast<const void*>(0x187fe80),leave,6) && !std::memcmp(reinterpret_cast<const void*>(0x187fed8),left,6);}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
bool InstallNativeBuff38StateHooks(NativeBuff38StateCallback next){
 if(enabled.load())return callback==next;
 if(!next || inflight || !Compatible())return false;
 callback=next;
 if(!enteredHook.Install(0x1882273,reinterpret_cast<void*>(&Entered),6) || !leavingHook.Install(0x187fe80,reinterpret_cast<void*>(&Leaving),6) || !leftHook.Install(0x187fed8,reinterpret_cast<void*>(&Left),6)){StopNativeBuff38StateHooks();return false;}
 enabled.store(true,std::memory_order_release);return true;
}
bool StopNativeBuff38StateHooks()noexcept{
 enabled.store(false,std::memory_order_release);
 if(InterlockedCompareExchange(&inflight,0,0))return false;
 const bool a=leftHook.Restore(),b=leavingHook.Restore(),c=enteredHook.Restore();
 if(a && b && c)callback=nullptr;
 return a && b && c;
}
}

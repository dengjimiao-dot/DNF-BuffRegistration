#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cstring>
#include "NativeRebuildCapture.h"
#include "Detour.h"
#include "NativeSignatures.h"
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;using Rebuild=unsigned(__thiscall*)(void*);using Level=unsigned(__thiscall*)(void*,unsigned);
Detour rebuildHook,preHook,professionHook;std::atomic<bool> enabled{false};volatile LONG inflight=0,watchers=0;
Ptr continuation=0x1896c10,levelEntry=0x19ae100;std::atomic<std::uint64_t> installation{0};
struct ExtraLevel {Ptr skill=0;unsigned learned=0,pre=0;bool seen=false;};
struct Frame {std::array<ExtraLevel,8> extra{};Frame* previous=nullptr;Ptr actor=0,skill=0,root=0;unsigned learned=0,pre=0;std::uint32_t generation=0;std::uint64_t install=0;bool target=false,invalid=false,seen=false;};
thread_local std::array<NativeRebuildObservation,8> extraReceipts{};
thread_local unsigned professionDepth=0;thread_local bool professionCompleted=false;
thread_local Frame* active=nullptr;thread_local NativeRebuildObservation receipt;thread_local std::uint64_t receiptInstallation=0,sequence=0;
bool RawBlock(Ptr at,void* out,std::size_t size)noexcept{__try{std::memcpy(out,reinterpret_cast<const void*>(at),size);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool Block(Ptr at,void* out,std::size_t size)noexcept{
 return RawBlock(at,out,size);
}
bool Target(Ptr actor,Ptr skill)noexcept{return ReadNativeBuff38CastIdentity(&Block,actor,skill)==NativeBuff38CastReadCode::Target;}
bool Source(Ptr actor,Ptr& skill)noexcept{
 std::array<std::uint32_t,5> role{};
 if(actor<0x10000 || actor>0xffffbe00u || !Block(actor+0x3880,role.data(),sizeof(role)))return false;
 for(const auto& target:BuffSupportConfig)if(target.enabled && target.skill.jobId==role[0] && target.specialization==role[3] && Block(actor+0x3cf0+target.skill.skillId*4,&skill,4) && skill && Target(actor,skill))return true;
 return false;
}
bool LevelCpp(Ptr skill,unsigned index,unsigned& out){try{out=reinterpret_cast<Level>(levelEntry)(reinterpret_cast<void*>(skill),index);return true;}catch(...){return false;}}
bool ReadLevel(Ptr skill,unsigned index,unsigned& out)noexcept{__try{return LevelCpp(skill,index,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
void __cdecl BindRoot(Ptr root)noexcept{if(active)active->root=root;}
__declspec(naked) unsigned __cdecl InvokeOriginal(Ptr,void*){__asm {
 push ebp
 mov ebp,esp
 lea eax,[esp-8]
 push eax
 call BindRoot
 add esp,4
 mov ecx,[ebp+8]
 call dword ptr[ebp+12]
 pop ebp
 ret
}}
struct Registers {Ptr edi,esi,ebp,oldEsp,ebx,edx,ecx,eax,flags;};
void __cdecl Observe(const Registers* registers)noexcept{
 auto* f=active;if(!f || !f->target || f->invalid || !enabled.load(std::memory_order_acquire) || f->install!=installation.load(std::memory_order_acquire))return;
 Ptr actor=0;unsigned slot=~0u;
 if(f->seen || registers->ebp!=f->root || registers->ebx || !RawBlock(registers->ebp-0x14,&actor,4) || actor!=f->actor || !RawBlock(registers->ebp-0x1c,&slot,4) || slot || !Target(f->actor,f->skill)) {f->invalid=true;return;}
 std::uint32_t after=0;
 if(!Block(0x3a5be84,&f->generation,4) || !ReadLevel(f->skill,0,f->learned) || !ReadLevel(f->skill,1,f->pre) || !Block(0x3a5be84,&after,4) || after!=f->generation || !Target(f->actor,f->skill)){f->invalid=true;return;}
 for(auto& extra:f->extra)if(extra.skill){
  if(!ReadLevel(extra.skill,0,extra.learned) || !ReadLevel(extra.skill,1,extra.pre))continue;
  extra.seen=true;
 }
 f->seen=true;
}
// The original5 bytes are executed verbatim before the observation. The next
// instruction is CMP/JNE at1896C10: no short branch is copied into a trampoline.
__declspec(naked) void Midpoint(){__asm {
 xor ebx,ebx
 mov [ebp-1ch],ebx
 pushfd
 cmp dword ptr[watchers],0
 jne slow
 popfd
 jmp dword ptr[continuation]
slow:
 popfd
 pushfd
 pushad
 mov edx,esp
 sub esp,220h
 and esp,0fffffff0h
 mov [esp+200h],edx
 fxsave [esp]
 cld
 push edx
 call Observe
 add esp,4
 fxrstor [esp]
 mov esp,[esp+200h]
 popad
 popfd
 jmp dword ptr[continuation]
}}
void Begin(Frame& f,Ptr actor)noexcept{
 InterlockedIncrement(&inflight);f.previous=active;if(active)active->invalid=true;
 f.actor=actor;f.install=installation.load(std::memory_order_acquire);if(receipt.actor==actor)receipt={};
 f.target=enabled.load(std::memory_order_acquire) && Source(actor,f.skill);
 if(f.target){receipt={};extraReceipts={};professionCompleted=false;InterlockedIncrement(&watchers);
  std::array<unsigned,5> role{};if(Block(actor+0x3880,role.data(),20)){
   unsigned next=0;
   for(const auto& buff:BuffSupportConfig){Ptr source=0;
    if(next<f.extra.size() && buff.enabled && buff.skill.jobId==role[0] && buff.specialization==role[3] && Block(actor+0x3cf0+buff.skill.skillId*4,&source,4) && source && source!=f.skill && Target(actor,source))f.extra[next++].skill=source;
   }
   Ptr demon=0;if(next<f.extra.size() && role[0]==4 && role[3]==4 && Block(actor+0x3cf0+123*4,&demon,4) && demon && Target(actor,demon))f.extra[next++].skill=demon;
   Ptr rune=0;if(next<f.extra.size() && role[0]==3 && role[3]==1 && Block(actor+0x3cf0+33*4,&rune,4) && rune && rune!=f.skill && Target(actor,rune))f.extra[next++].skill=rune;
   for(const auto* dep:{&BulletMasteryDependency,&FemaleBulletDependency,&MaleBowgunDependency,&FemaleBowgunDependency,&SnakeSwordLevelDependency}){Ptr source=0;
    if(next<f.extra.size() && dep->skill.jobId==role[0] && dep->specialization==role[3] && Block(actor+0x3cf0+dep->skill.skillId*4,&source,4) && source && source!=f.skill && Target(actor,source))f.extra[next++].skill=source;
   }
   for(const auto& link:BuffFeatureDependencies){const auto& dep=link.dependency;Ptr source=0;
    if(next>=f.extra.size() || dep.skill.jobId!=role[0] || dep.specialization!=role[3] || !Block(actor+0x3cf0+dep.skill.skillId*4,&source,4) || !source || source==f.skill || !Target(actor,source))continue;
    bool duplicate=false;for(const auto& row:f.extra)if(row.skill==source)duplicate=true;
    if(!duplicate)f.extra[next++].skill=source;
   }
  }
 }active=&f;
}
void End(Frame& f,bool normal)noexcept{
 if(f.target){
  unsigned learned=0,finalLevel=0;std::uint32_t generation=0;
  if(normal && enabled.load(std::memory_order_acquire) && f.install==installation.load(std::memory_order_acquire) && f.seen && !f.invalid && Target(f.actor,f.skill) && Block(0x3a5be84,&generation,4) && generation==f.generation && ReadLevel(f.skill,0,learned) && learned==f.learned && ReadLevel(f.skill,1,finalLevel) && Target(f.actor,f.skill)){
   receipt={NativeRebuildReadCode::Observed,f.actor,f.skill,++sequence,generation,learned,f.pre,finalLevel,false};receiptInstallation=installation.load(std::memory_order_acquire);
   for(unsigned i=0;i<f.extra.size();++i){const auto& extra=f.extra[i];unsigned l=0,v=0;
    if(extra.seen && Target(f.actor,extra.skill) && ReadLevel(extra.skill,0,l) && l==extra.learned && ReadLevel(extra.skill,1,v))extraReceipts[i]={NativeRebuildReadCode::Observed,f.actor,extra.skill,sequence,generation,l,extra.pre,v,false};
   }
  }else{receipt={};extraReceipts={};}
  InterlockedDecrement(&watchers);
 }
 active=f.previous;InterlockedDecrement(&inflight);
}
unsigned __fastcall OnRebuild(void* actor,void*){
 Frame frame;Begin(frame,reinterpret_cast<Ptr>(actor));unsigned result=0;
 __try{result=InvokeOriginal(reinterpret_cast<Ptr>(actor),rebuildHook.bridge);}
 __finally{End(frame,AbnormalTermination()==FALSE);}
 return result;
}
// 2004D50 first calls the generic rebuild, then derives Falling Soul from
// Demon Force. Publish only after this outer native method returns normally.
unsigned __fastcall OnProfessionRebuild(void* actor,void*){
 const auto before=sequence,install=installation.load(std::memory_order_acquire);const auto address=reinterpret_cast<Ptr>(actor);
 Ptr source=0;const BuffSupport* target=nullptr;
 const bool tracked=Block(address+0x3cf0+131*4,&source,4) && ReadNativeBuff38CastIdentity(&Block,address,source,&target)==NativeBuff38CastReadCode::Target && target->skill.jobId==4 && target->skill.skillId==131;
 const bool outer=tracked && professionDepth++==0;InterlockedIncrement(&inflight);unsigned result=0;
 __try{result=reinterpret_cast<Rebuild>(professionHook.bridge)(actor);}
 __finally{
  if(tracked)--professionDepth;
  if(tracked && outer){
   unsigned learned=0,final=0;std::uint32_t generation=0;
   if(AbnormalTermination()==FALSE && enabled.load() && install==installation.load() && receipt.sequence>before && receipt.actor==address && receiptInstallation==install && Target(address,receipt.sourceSkill) &&
    Block(0x3a5be84,&generation,4) && generation==receipt.generation && ReadLevel(receipt.sourceSkill,0,learned) && learned==receipt.learned && ReadLevel(receipt.sourceSkill,1,final)){
    receipt.finalEffective=final;professionCompleted=true;
   }else{receipt={};extraReceipts={};professionCompleted=false;}
  }else if(tracked){receipt={};extraReceipts={};professionCompleted=false;}
  InterlockedDecrement(&inflight);
 }
 return result;
}
bool Compatible()noexcept{
 __try{
  if(reinterpret_cast<Ptr>(GetModuleHandleW(nullptr))!=0x400000 || !IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE))return false;
  for(const auto& sig:Signatures)if(std::memcmp(reinterpret_cast<const void*>(sig.address),sig.bytes,sig.size))return false;
  return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
bool InstallNativeRebuildCapture(){
 if(enabled.load())return true;if(!Compatible())return false;
 if(!rebuildHook.Install(0x1896900,reinterpret_cast<void*>(&OnRebuild),5) || !preHook.Install(0x1896c0b,reinterpret_cast<void*>(&Midpoint),5) || !professionHook.Install(0x2004d50,reinterpret_cast<void*>(&OnProfessionRebuild),5)){professionHook.Restore();preHook.Restore();rebuildHook.Restore();return false;}
 ++installation;enabled.store(true,std::memory_order_release);return true;
}
bool StopNativeRebuildCapture()noexcept{
 enabled.store(false,std::memory_order_release);++installation;receipt={};
 if(InterlockedCompareExchange(&inflight,0,0))return false;
 const bool a=professionHook.Restore(),b=preHook.Restore(),c=rebuildHook.Restore();return a && b && c;
}
NativeRebuildObservation ReadObservedNativeRebuild(Ptr actor,Ptr skill)noexcept{
 if(!enabled.load(std::memory_order_acquire))return {NativeRebuildReadCode::Disabled};
 if(InterlockedCompareExchange(&inflight,0,0))return {NativeRebuildReadCode::Busy};
 if(!receipt.sequence || receiptInstallation!=installation.load(std::memory_order_acquire))return {};
 const BuffSupport* target=nullptr;
 if(ReadNativeBuff38CastIdentity(&Block,actor,receipt.sourceSkill,&target)==NativeBuff38CastReadCode::Target && target->skill.jobId==4 && target->skill.skillId==131 && !professionCompleted)return {};
 auto observed=receipt;
 if(skill!=observed.sourceSkill)for(const auto& extra:extraReceipts)if(extra.sourceSkill==skill){observed=extra;break;}
 if(actor!=observed.actor || skill!=observed.sourceSkill || !Target(actor,skill))return {NativeRebuildReadCode::NotCurrentTarget};
 std::uint32_t generation=0;if(!Block(0x3a5be84,&generation,4))return {NativeRebuildReadCode::ReadFailed};
 // The cache counter is global (including other actors/native cache updates),
 // not this character's equipment revision. Revalidate the current target's
 // actual levels instead of expiring a still-valid receipt across callbacks.
 unsigned learned=0,finalLevel=0;std::uint32_t after=0;
 if(!ReadLevel(skill,0,learned) || !ReadLevel(skill,1,finalLevel) || !Block(0x3a5be84,&after,4))return {NativeRebuildReadCode::ReadFailed};
 if(!Target(actor,skill))return {NativeRebuildReadCode::NotCurrentTarget};
 if(after!=generation)return {NativeRebuildReadCode::GenerationChanged};
 if(learned!=observed.learned || finalLevel!=observed.finalEffective)return {NativeRebuildReadCode::LevelChanged};
 // Capture the CURRENT cache stamp for the same-call baseline/source check.
 // The worn-view native recomputation still has to certify the remembered pre.
 auto current=observed;current.generation=generation;return current;
}
}

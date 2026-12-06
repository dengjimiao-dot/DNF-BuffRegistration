#include "Win32SkillOps.h"
#include <array>
#include <stdexcept>
namespace buffreg::client {
namespace {
static_assert(sizeof(void*)==4,"A21 Win32 only");
using Method2=void(__thiscall*)(void*,unsigned,unsigned);
struct LevelActor {const std::uintptr_t* table;void* skill;void* classInfo;unsigned targetId;};
void* __fastcall ClassInfo(LevelActor* actor,void*) {return actor->classInfo;}
void* __fastcall SkillLookup(LevelActor* actor,void*,unsigned skill,unsigned flag) {
 return skill==actor->targetId && flag==1?actor->skill:nullptr;
}
const std::array<std::uintptr_t,0xad0/4>& LevelTable(){
 static const auto table=[] {std::array<std::uintptr_t,0xad0/4> value{};
  value[0x9dc/4]=reinterpret_cast<std::uintptr_t>(&ClassInfo);
  value[0xacc/4]=reinterpret_cast<std::uintptr_t>(&SkillLookup);return value;}();
 return table;
}
struct FallingActor {const std::uintptr_t* table;std::uintptr_t skill,dependency,classInfo,source;bool staticRead=true;};
void* __fastcall FallingClass(FallingActor* a,void*){return reinterpret_cast<void*>(a->classInfo);}
void* __fastcall FallingLookup(FallingActor* a,void*,unsigned id,unsigned flag){if(flag!=1)return nullptr;
 // Only the first131 lookup feeds native static parameter0 (actor=0). Keep
 // that receiver canonical; private controls never enter a parameter getter.
 if(id==131 && a->staticRead){a->staticRead=false;return reinterpret_cast<void*>(a->source);}
 return reinterpret_cast<void*>(id==131?a->skill:id==123?a->dependency:0);}
unsigned __fastcall FallingLearned(FallingActor* a,void*,unsigned id){auto p=reinterpret_cast<void*>(id==131?a->skill:id==123?a->dependency:0);return p?reinterpret_cast<unsigned(__thiscall*)(void*,unsigned)>(0x19ae100)(p,0):0;}
// Reproduce only the original prologue. Enter immediately AFTER its generic
// rebuild call; all remaining branches, caps and protected writes are native.
__declspec(naked) void __fastcall FallingTail(void*,void*){__asm {
 push ebp
 mov ebp,esp
 push ecx
 push esi
 mov esi,ecx
 mov eax,02004d5ch
 jmp eax
}}
void InvokeFallingTail(std::uintptr_t skill,FallingActor& actor){
 auto* owner=reinterpret_cast<std::uintptr_t*>(skill+0x70);const auto previous=*owner;
 __try{*owner=reinterpret_cast<std::uintptr_t>(&actor);FallingTail(&actor,nullptr);}
 __finally{*owner=previous;}
}
void InvokeEquipmentLevel(std::uintptr_t entry,std::uintptr_t skill,LevelActor& actor,std::uintptr_t input){
 // Native 19AC6E0 chooses a profession-specific maximum through skill+70,
 // even though equipment enumeration already received the actor facade.
 // Metadata copying intentionally leaves the control object's owner null.
 // Bind only this private calculation object for the synchronous native call;
 // restore before any later read/destruction, including C++ and SEH unwind.
 auto* owner=reinterpret_cast<std::uintptr_t*>(skill+0x70);const auto previous=*owner;
 __try{*owner=reinterpret_cast<std::uintptr_t>(&actor);reinterpret_cast<void(__thiscall*)(void*,void*)>(entry)(&actor,reinterpret_cast<void*>(input));}
 __finally{*owner=previous;}
}
}
SkillAllocation Win32SkillOps::NewControlSkill(std::uintptr_t source){
 if(!validated_ || !source)throw std::runtime_error("Native control unavailable");
 if(!controls_)controls_=std::make_shared<NativeControlSkillPool>(OpenNativeControlSkillOps());
 auto capture=controls_->Capture(source);if(capture.code!=ControlSkillCode::Ready)throw std::runtime_error("Native control capture failed");
 return std::move(capture.skill);
}
bool Win32SkillOps::CollectControlSkills()noexcept{return !controls_ || controls_->Collect();}
bool Win32SkillOps::StopControlSkills()noexcept{return !controls_ || controls_->Stop();}
void Win32SkillOps::AbandonControlSkills()noexcept{if(controls_)controls_->Abandon();}
ControlSkillDiagnostic Win32SkillOps::ControlDiagnostic()const noexcept{return controls_?controls_->Diagnostic():ControlSkillDiagnostic{};}
SkillAllocation Win32SkillOps::NewSkill(std::uintptr_t source){
 // Preparation only. Parameter scopes retain sourceSkill as their receiver,
 // so neither this allocation nor its protected metadata enters that root.
 return NewControlSkill(source);
}
unsigned Win32SkillOps::Level(std::uintptr_t skill,unsigned index){
 if(!validated_ || index>1)throw std::runtime_error("Native level unavailable");
 return reinterpret_cast<unsigned(__thiscall*)(void*,unsigned)>(0x19ae100)(reinterpret_cast<void*>(skill),index);
}
void Win32SkillOps::SetLevel(std::uintptr_t skill,unsigned index,unsigned value){
 if(!validated_ || index>1)throw std::runtime_error("Native level unavailable");
 reinterpret_cast<Method2>(0x19ae060)(reinterpret_cast<void*>(skill),index,value);
}
void Win32SkillOps::FinishFallingSoul(std::uintptr_t skill,std::uintptr_t classInfo,std::uintptr_t dependency,std::uintptr_t source){
 if(!validated_ || !skill || !classInfo || !dependency || !source || source==skill || source==dependency)throw std::runtime_error("Native Falling Soul dependency unavailable");
 std::array<std::uintptr_t,0xad0/4> table{};table[0x9dc/4]=reinterpret_cast<std::uintptr_t>(&FallingClass);table[0xacc/4]=reinterpret_cast<std::uintptr_t>(&FallingLookup);table[0xa90/4]=reinterpret_cast<std::uintptr_t>(&FallingLearned);
 FallingActor actor{table.data(),skill,dependency,classInfo,source};InvokeFallingTail(skill,actor);
}
void Win32SkillOps::FinishEquipmentLevel(std::uintptr_t skill,std::uintptr_t ownedProgram, unsigned targetId){
 if(!validated_ || !skill || !ownedProgram || targetId>=512)throw std::runtime_error("Native level finalizer unavailable");
 //1836D50 reads the active table directly. Preserve its exact loop/setter; only
 // slot38 exists in this private calculation actor, never any live role table.
 std::array<std::uintptr_t,0x3cf0/4+512> actor{};actor[0x3cf0/4+targetId]=skill;
 reinterpret_cast<void(__thiscall*)(void*)>(ownedProgram)(actor.data());
}
void Win32SkillOps::AddEquipmentAttribute(std::uintptr_t skill,std::uintptr_t attribute,std::uintptr_t classInfo, unsigned targetId){
 if(!validated_ || !skill || !attribute || !classInfo || !attributeEntry_)throw std::runtime_error("Native equipment attribute unavailable");
 // The original entry consumes both native20B level vectors, then both40B
 // property vectors. All filtering, protected reads and caps stay native.
 // Its actor facade exposes only the private38 object; no live role lookup.
 LevelActor actor{LevelTable().data(),reinterpret_cast<void*>(skill),reinterpret_cast<void*>(classInfo),targetId};
 InvokeEquipmentLevel(attributeEntry_,skill,actor,attribute);
}
void Win32SkillOps::AddEquipmentRows(std::uintptr_t skill,std::uintptr_t rows,std::uintptr_t classInfo, unsigned targetId){
 if(!validated_ || !skill || !rows || !classInfo || !rowEntry_)throw std::runtime_error("Native equipment unavailable");
 LevelActor actor{LevelTable().data(),reinterpret_cast<void*>(skill),reinterpret_cast<void*>(classInfo),targetId};
 InvokeEquipmentLevel(rowEntry_,skill,actor,rows);
}
}

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include <limits>
#include <thread>
#include "NativeActorQualificationRead.h"
#include "NativeBuffProfession.h"
namespace buffreg::client {
namespace {
using Code=NativeActorQualificationReadCode;
bool Block(std::uintptr_t at,void* out,std::size_t size)noexcept{__try{std::memcpy(out,reinterpret_cast<const void*>(at),size);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool Compatible()noexcept{
 const unsigned char qualification[]{0x55,0x8b,0xec,0x83,0xec,0x20,0xf6,0x05,0xc0,0xb0,0x9a,0x03,0x01,0x53,0x8b,0xd9};
 const unsigned char condition[]{0x55,0x8b,0xec,0x83,0xec,0x24,0x53,0x8b,0x5d,0x08,0x57,0x8b,0xf9,0x89,0x7d,0xf8};
 __try{return reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))==0x400000 && !std::memcmp(reinterpret_cast<const void*>(0x1803ae0),qualification,sizeof(qualification)) && !std::memcmp(reinterpret_cast<const void*>(0x17fa1d0),condition,sizeof(condition))
  && !std::memcmp(reinterpret_cast<const void*>(0x1563d33),"\xe8\xa8\xfd\x29\x00",5)
  && !std::memcmp(reinterpret_cast<const void*>(0x1563d46),"\x83\xf8\x08\x75\x6a",5)
  && !std::memcmp(reinterpret_cast<const void*>(0x1833ac0),"\x8b\x81\x80\x38\x00\x00\xc3",7);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
struct Observation {std::uintptr_t table=0;std::uint32_t generation=0;unsigned char flag=0;};
}
struct NativeActorQualificationReader::State {
 const std::thread::id owner=std::this_thread::get_id();inventory::NativeReadValidation validate;void** actorLocation;const std::uint32_t* generation;
 State(inventory::NativeReadValidation v,void** actor,const std::uint32_t* gen):validate(std::move(v)),actorLocation(actor),generation(gen){}
 bool Identity(std::uintptr_t actor,std::uint64_t role,std::uint64_t read)const noexcept{
  std::uintptr_t current=0;return std::this_thread::get_id()==owner && inventory::ValidateNativeRead(validate,role,read) && Block(reinterpret_cast<std::uintptr_t>(actorLocation),&current,4) && current==actor;
 }
 Code Observe(std::uintptr_t actor,Observation& out)const noexcept{
  std::uintptr_t entry=0;if(!Block(actor,&out.table,4) || !out.table || out.table>std::numeric_limits<std::uintptr_t>::max()-0x748 || !Block(out.table+0x744,&entry,4))return Code::NativeFailure;
  if(entry!=0x1803ae0){
   // The actual Sword Soul uses 01563C70, whose normal path calls the
   // base qualifier and returns its result. Its additional gate is job8 only;
   // Match the known getter and, for additional professions, the native profession table.
   std::uintptr_t jobGetter=0;unsigned job=~0u;
   const auto* profession=BuffProfessionForTable(out.table);
   if(entry!=0x1563c70 || !Block(out.table+0x5e0,&jobGetter,4) || jobGetter!=0x1833ac0 || !Block(actor+0x3880,&job,4) || (job!=0 && job!=11 && job!=1 && job!=7 && job!=2 && job!=5 && job!=8 && job!=3 && !(profession && profession->MatchesJob(job))))return Code::UnsupportedObject;
  }
  return Block(reinterpret_cast<std::uintptr_t>(generation),&out.generation,4) && Block(actor+0x5f00,&out.flag,1)?Code::Ready:Code::NativeFailure;
 }
 bool EventCurrent(std::uintptr_t actor,std::uint64_t role,std::uint64_t read,const Observation& expected)const noexcept{
  if(!Identity(actor,role,read))return false;Observation now;return Observe(actor,now)==Code::Ready && now.table==expected.table;
 }
 bool Current(std::uintptr_t actor,std::uint64_t role,std::uint64_t read,const Observation& expected)const noexcept{
  if(!Identity(actor,role,read))return false;Observation now;return Observe(actor,now)==Code::Ready && now.table==expected.table && now.generation==expected.generation && now.flag==expected.flag;
 }
};
NativeActorQualificationReader::NativeActorQualificationReader(std::shared_ptr<State> p):state_(std::move(p)){}
NativeActorQualificationRead NativeActorQualificationReader::Read(std::uintptr_t actor,std::shared_ptr<const void> hold,std::uint64_t role,std::uint64_t read){
 return ReadImpl(actor,std::move(hold),role,read,false);
}
NativeActorQualificationRead NativeActorQualificationReader::ReadNativeCall(std::uintptr_t actor,std::uint64_t role,std::uint64_t read){return ReadImpl(actor,{},role,read,true);}
NativeActorQualificationRead NativeActorQualificationReader::ReadImpl(std::uintptr_t actor,std::shared_ptr<const void> hold,std::uint64_t role,std::uint64_t read,bool borrowed){
 if(!state_)return {};auto p=state_;if(std::this_thread::get_id()!=p->owner)return {Code::WrongThread};
 if(actor<0x10000 || actor>std::numeric_limits<std::uintptr_t>::max()-0x5f01 || !role || !read)return {};
 if(!hold && !borrowed)return {Code::UnownedActor};if(!p->Identity(actor,role,read))return {Code::StaleContext};
 Observation first,after;const auto observed=p->Observe(actor,first);if(observed!=Code::Ready)return {observed};
 if(!p->Identity(actor,role,read))return {Code::StaleContext};
 if(p->Observe(actor,after)!=Code::Ready || first.table!=after.table || first.generation!=after.generation || first.flag!=after.flag)return {Code::ChangedDuringRead};
 NativeActorQualificationInput input;input.actor=actor;input.actorLease=hold;input.nativeCallBorrowed=borrowed;input.generation=first.generation;input.flag=first.flag;
 try{input.current=[p,actor,role,read,first,hold]{static_cast<void>(hold);return p->Current(actor,role,read,first);};input.eventCurrent=[p,actor,role,read,first,hold]{static_cast<void>(hold);return p->EventCurrent(actor,role,read,first);};}catch(...){return {Code::NativeFailure};}
 return {Code::Ready,std::move(input)};
}
std::unique_ptr<NativeActorQualificationReader> OpenNativeActorQualificationReader(inventory::NativeReadValidation check){
 if(!check || !Compatible())return {};return std::make_unique<NativeActorQualificationReader>(std::make_shared<NativeActorQualificationReader::State>(std::move(check),reinterpret_cast<void**>(0x3b3dfb8),reinterpret_cast<const std::uint32_t*>(0x3a5be84)));
}
}

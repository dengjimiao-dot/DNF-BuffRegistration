#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeActorQualificationProgram.h"
#include "NativeActorQualificationImage.h"
#include "NativeActorConditionImage.h"
namespace buffreg::client {
namespace {
struct Owner {
 void* pages=nullptr;NativeQualificationCache cache;std::shared_ptr<const void> actorLease;
 ~Owner(){if(pages)VirtualFree(pages,0,MEM_RELEASE);}
};
bool Current(const NativeActorQualificationInput& input)noexcept{try{return input.current && input.current();}catch(...){return false;}}
void Put(unsigned char* p,unsigned offset,std::uint32_t value){std::memcpy(p+offset,&value,4);}
}
NativeActorQualificationCapture BuildNativeActorQualificationProgram(const NativeActorQualificationInput& input,const NativeActorQualificationSeeds& seeds,NativeQualificationCachePool& pool,std::uintptr_t preferred){
 using Code=NativeActorQualificationProgramCode;
 NativeActorQualificationInput frozen;try{frozen=input;}catch(...){return {Code::AllocationFailed};}
 if((frozen.phase!=NativeQualificationPhase::Preparation && frozen.phase!=NativeQualificationPhase::EventExecution) || (frozen.phase==NativeQualificationPhase::EventExecution && frozen.actor>0xffffa0ffu) || frozen.actor<0x10000 || (!frozen.actorLease && !frozen.nativeCallBorrowed) || !frozen.generation || !frozen.flag || !frozen.current || (preferred && ((preferred&0xffff) || preferred<0x10000 || preferred>0xffff0000u)))return {};
 if(!Current(frozen))return {Code::StaleContext};
 auto cache=pool.Create();if(cache.code!=inventory::AttributeCaptureCode::Ready)return {cache.code==inventory::AttributeCaptureCode::NativeFault?Code::NativeFault:Code::CacheFailure,{},cache.code};
 std::shared_ptr<Owner> owner;try{owner=std::make_shared<Owner>();owner->cache=std::move(cache.cache);owner->actorLease=frozen.actorLease;}catch(...){return {Code::AllocationFailed};}
 owner->pages=VirtualAlloc(reinterpret_cast<void*>(preferred),0x3000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!owner->pages)return {Code::AllocationFailed};
 const auto base=reinterpret_cast<std::uintptr_t>(owner->pages);const auto generation=base+0x2000,capturedFlag=generation+4;
 const bool nativeState=frozen.phase==NativeQualificationPhase::EventExecution;const auto flag=nativeState?frozen.actor+0x5f00:capturedFlag;
 auto qualifier=BuildNativeActorQualificationImage(seeds.qualification,static_cast<unsigned>(base+0x40),static_cast<unsigned>(generation),static_cast<unsigned>(owner->cache.address),static_cast<unsigned>(base+0x1000));
 auto lower=BuildNativeActorConditionImage(seeds.condition,static_cast<unsigned>(base+0x1000),static_cast<unsigned>(flag),static_cast<unsigned>(EventQualificationSourceGetterAddress()));
 if(qualifier.status!=SetCountImageStatus::Ready || lower.status!=SetCountImageStatus::Ready || qualifier.bytes.size()>0xfc0 || lower.bytes.size()>0x1000)return {Code::IncompatibleCode};
 auto bytes=static_cast<unsigned char*>(owner->pages);std::memcpy(bytes+0x40,qualifier.bytes.data(),qualifier.bytes.size());std::memcpy(bytes+0x1000,lower.bytes.data(),lower.bytes.size());
 // Keep the original thiscall ABI; foreign actors never touch private cache.
 bytes[0]=0x81;bytes[1]=0xf9;Put(bytes,2,static_cast<unsigned>(frozen.actor));bytes[6]=0x0f;bytes[7]=0x85;Put(bytes,8,0x20-12);bytes[12]=0xe9;Put(bytes,13,0x40-17);
 const unsigned char reject[]{0x33,0xc0,0xc2,0x04,0x00};std::memcpy(bytes+0x20,reject,sizeof(reject));
 Put(bytes,0x2000,~*frozen.generation);bytes[0x2004]=*frozen.flag;
 DWORD old=0;if(!VirtualProtect(owner->pages,0x2000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),owner->pages,0x2000))return {Code::AllocationFailed};
 if(!Current(frozen))return {Code::StaleContext};
 return {Code::Ready,{{frozen.actor,base,owner,nativeState},base,base+0x40,base+0x1000,owner->cache.address,generation,flag,capturedFlag},inventory::AttributeCaptureCode::Ready};
}
}

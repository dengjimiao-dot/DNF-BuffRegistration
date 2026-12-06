#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include <thread>
#include "NativeSetAttributeRead.h"
namespace buffreg::client::inventory {
namespace {
static_assert(sizeof(void*)==4,"A21 Win32 only");
struct Iterator {std::uintptr_t proxy=0,unused=0,node=0;};
using NativeFindFn=Iterator*(__thiscall*)(void*,Iterator*,const unsigned*);
using NativeEndFn=Iterator*(__thiscall*)(void*,Iterator*);
BorrowedSetAttribute ReadGuard(NativeFindFn find,NativeEndFn end,std::uintptr_t holder,unsigned count)noexcept {
 __try {
  if(!holder || holder%4 || count>32)return {};
  Iterator found{},last{};
  if(find(reinterpret_cast<void*>(holder),&found,&count)!=&found || end(reinterpret_cast<void*>(holder),&last)!=&last)return {};
  if(!found.proxy || !last.proxy)return {};
  const auto owner=*reinterpret_cast<const std::uintptr_t*>(found.proxy);
  if(!owner || owner!=*reinterpret_cast<const std::uintptr_t*>(last.proxy))return {};
  if(!found.node || !last.node)return {};
  if(found.node==last.node)return {SetLookupCode::Missing,0};
  if(!found.node || !last.node || found.node%4 || found.node==*reinterpret_cast<const std::uintptr_t*>(owner+4) ||
     found.node>0xffffffffu-(12+NativeAttributeBytes))return {};
  return {SetLookupCode::Found,found.node+12};
 }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
class Lookup final:public NativeSetAttributeLookup {
 const std::thread::id owner_=std::this_thread::get_id();
 const NativeFindFn find_;const NativeEndFn end_;
public:
 Lookup(std::uintptr_t find,std::uintptr_t end):find_(reinterpret_cast<NativeFindFn>(find)),end_(reinterpret_cast<NativeEndFn>(end)){}
 BorrowedSetAttribute Find(std::uintptr_t holder,unsigned count)override{if(std::this_thread::get_id()!=owner_)return {};return ReadGuard(find_,end_,holder,count);}
};
bool Compatible()noexcept {
 __try {
  const unsigned char find[]={0x55,0x8b,0xec,0x83,0xec,0x14,0x8b,0x45,0x0c,0x53,0x56,0x8b};
  const unsigned char end[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08,0x56,0x83,0xc1,0x08,0xe8};
  return reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))==0x400000 &&
   std::memcmp(reinterpret_cast<void*>(0x1545000),find,sizeof(find))==0 &&
   std::memcmp(reinterpret_cast<void*>(0x22fc2d0),end,sizeof(end))==0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
std::unique_ptr<NativeSetAttributeLookup> OpenNativeSetAttributeLookup(){
 if(!Compatible())return {};return std::make_unique<Lookup>(0x1545000,0x22fc2d0);
}
}

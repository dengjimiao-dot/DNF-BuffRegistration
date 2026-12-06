#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeQualificationCache.h"
#include "NativeQualificationCacheProfile.h"
namespace buffreg::client {
namespace {
using inventory::AttributeCall;
static_assert(sizeof(void*)==4,"A21 qualification cache requires Win32");
struct Api {std::uintptr_t construct=0,release=0,destroyList=0;};
AttributeCall ConstructCpp(const Api& api,std::uintptr_t p){try{const unsigned zero=0;reinterpret_cast<void(__thiscall*)(void*,const unsigned*,const unsigned*)>(api.construct)(reinterpret_cast<void*>(p),&zero,&zero);return AttributeCall::Ok;}catch(...){return AttributeCall::CppFailure;}}
AttributeCall Construct(const Api& api,std::uintptr_t p)noexcept{__try{return ConstructCpp(api,p);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}}
AttributeCall DestroyCpp(const Api& api,std::uintptr_t p){
 try{
  // Exact 17F4C37..17F4C7C owner cleanup sequence. The native list destructor
  // releases remaining map nodes, sentinel and proxy, not just cached results.
  auto words=reinterpret_cast<std::uintptr_t*>(p);auto release=reinterpret_cast<void(__cdecl*)(void*)>(api.release);
  if(words[7])release(reinterpret_cast<void*>(words[7]));
  const auto proxy=words[6];words[7]=words[8]=words[9]=0;release(reinterpret_cast<void*>(proxy));words[6]=0;
  reinterpret_cast<void(__thiscall*)(void*)>(api.destroyList)(reinterpret_cast<void*>(p+8));return AttributeCall::Ok;
 }catch(...){return AttributeCall::CppFailure;}
}
AttributeCall Destroy(const Api& api,std::uintptr_t p)noexcept{__try{return DestroyCpp(api,p);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}}
class Ops final:public NativeQualificationCacheOps {
 const Api api_;
public:explicit Ops(Api api):api_(api){}
 AttributeCall Construct(std::uintptr_t p)override{return ::buffreg::client::Construct(api_,p);}
 AttributeCall Destroy(std::uintptr_t p)override{return ::buffreg::client::Destroy(api_,p);}
};
bool Compatible()noexcept{__try{if(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return false;for(const auto& sig:QualificationCacheSignatures)if(std::memcmp(reinterpret_cast<const void*>(sig.address),sig.bytes.data(),sig.size))return false;return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
}
std::shared_ptr<NativeQualificationCacheOps> OpenNativeQualificationCacheOps(){return Compatible()?std::make_shared<Ops>(Api{0x27626f0,0x2c5f77e,0x2871b40}):nullptr;}
}

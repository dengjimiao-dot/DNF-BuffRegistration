#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeControlSkill.h"
namespace buffreg::client {
namespace {
static_assert(sizeof(void*)==4,"A21 controls require Win32");
struct Entries {std::uintptr_t construct,copy,destroy;};
ControlSkillCall InvokeCpp(const Entries& e,unsigned kind,std::uintptr_t target,std::uintptr_t source){
 try{
  if(kind==0)reinterpret_cast<void(__thiscall*)(void*,unsigned,unsigned)>(e.construct)(reinterpret_cast<void*>(target),0,0);
  else if(kind==1)reinterpret_cast<void(__thiscall*)(void*,const void*)>(e.copy)(reinterpret_cast<void*>(target),reinterpret_cast<const void*>(source));
  else reinterpret_cast<void(__thiscall*)(void*)>(e.destroy)(reinterpret_cast<void*>(target));
  return ControlSkillCall::Ok;
 }catch(...){return ControlSkillCall::Failure;}
}
ControlSkillCall Guard(const Entries& e,unsigned kind,std::uintptr_t target,std::uintptr_t source=0)noexcept {
 __try{return InvokeCpp(e,kind,target,source);}__except(EXCEPTION_EXECUTE_HANDLER){return ControlSkillCall::NativeFault;}
}
class Win32Controls final:public ControlSkillNativeOps {
 const Entries entries_;
public:
 explicit Win32Controls(Entries e):entries_(e){}
 ControlSkillCall Construct(std::uintptr_t target)override{return Guard(entries_,0,target);}
 ControlSkillCall Copy(std::uintptr_t target,std::uintptr_t source)override{return Guard(entries_,1,target,source);}
 ControlSkillCall Destroy(std::uintptr_t target)override{return Guard(entries_,2,target);}
};
bool Compatible()noexcept {
 const unsigned char ctor[]{0x55,0x8b,0xec,0x6a,0xff,0x68,0xe3,0xb5,0xde,0x2};const unsigned char copy[]{0x55,0x8b,0xec,0x81,0xec,0xc,0x2,0x0,0x0,0xa1};const unsigned char dtor[]{0x55,0x8b,0xec,0x6a,0xff,0x68,0xc3,0xb9,0xde,0x2};
 __try{return reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))==0x400000 &&
  !std::memcmp(reinterpret_cast<const void*>(0x19c65b0),ctor,sizeof(ctor)) &&
  !std::memcmp(reinterpret_cast<const void*>(0x19d2cf0),copy,sizeof(copy)) &&
  !std::memcmp(reinterpret_cast<const void*>(0x19d4000),dtor,sizeof(dtor));}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
std::shared_ptr<ControlSkillNativeOps> OpenNativeControlSkillOps(){return Compatible()?std::make_shared<Win32Controls>(Entries{0x19c65b0,0x19d2cf0,0x19d4000}):nullptr;}
}

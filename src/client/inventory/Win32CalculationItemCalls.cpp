#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeCalculationItem.h"
#include "../NativeEquipmentParameterConsumer.h"
namespace buffreg::client::inventory {
namespace {
static_assert(sizeof(void*)==4,"A21 calculation items require Win32");
bool Compatible()noexcept{
 __try{
  if(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return false;
  const unsigned char factory[]={0x55,0x8b,0xec,0x6a,0xff,0x68,0xa8,0xf7};
  const unsigned char owner[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x89,0x81};
  const unsigned char supplement[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x8b,0x10};
  const unsigned char helper[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x89,0x81,0xb0,0x01,0x00,0x00,0x5d,0xc2,0x04,0x00};
  const unsigned char emblems[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x53,0x8b,0x5d,0x08,0x56,0x53,0x8b,0xf1};
  if(std::memcmp(reinterpret_cast<void*>(0x169f3d0),emblems,sizeof(emblems)))return false;
  if(std::memcmp(reinterpret_cast<void*>(0xc89d80),helper,sizeof(helper)))return false;
  return !std::memcmp(reinterpret_cast<void*>(0x1a85220),factory,sizeof(factory)) && !std::memcmp(reinterpret_cast<void*>(0x166f2d0),owner,sizeof(owner)) && !std::memcmp(reinterpret_cast<void*>(0xee6f10),supplement,sizeof(supplement));
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
AttributeCall CreateCpp(unsigned id,std::uintptr_t record,unsigned flag,unsigned variant,std::uintptr_t& out){
 try{out=reinterpret_cast<std::uintptr_t(__cdecl*)(unsigned,const void*,unsigned,unsigned)>(0x1a85220)(id,reinterpret_cast<const void*>(record),flag,variant);return out?AttributeCall::Ok:AttributeCall::UnsupportedSource;}catch(...){return AttributeCall::NativeFault;}
}
AttributeCall Create(unsigned id,std::uintptr_t record,unsigned flag,unsigned variant,std::uintptr_t& out)noexcept{
 out=0;__try{return CreateCpp(id,record,flag,variant,out);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}
}
AttributeCall UpdateCpp(std::uintptr_t entry,std::uintptr_t item,std::uintptr_t argument){
 try{reinterpret_cast<void(__thiscall*)(void*,std::uintptr_t)>(entry)(reinterpret_cast<void*>(item),argument);return AttributeCall::Ok;}catch(...){return AttributeCall::NativeFault;}
}
AttributeCall Update(std::uintptr_t entry,std::uintptr_t item,std::uintptr_t argument)noexcept{
 __try{return UpdateCpp(entry,item,argument);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}
}
AttributeCall DeleteCpp(std::uintptr_t item){
 try{const auto entry=(*reinterpret_cast<const std::uintptr_t*const*>(item))[0x0c/4];reinterpret_cast<void*(__thiscall*)(void*,unsigned)>(entry)(reinterpret_cast<void*>(item),1);return AttributeCall::Ok;}catch(...){return AttributeCall::NativeFault;}
}
AttributeCall Delete(std::uintptr_t item)noexcept{__try{return DeleteCpp(item);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}}
bool SupportedOwner(std::uintptr_t item)noexcept{
 __try{
  const auto helper=*reinterpret_cast<const std::uintptr_t*>(item+0x12d0);
  return !helper || (*reinterpret_cast<const std::uintptr_t*const*>(helper))[0x64/4]==0xc89d80;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
class Calls final:public NativeCalculationItemCalls {
 std::shared_ptr<const NativeParameterCalls> parameters_;
public:
 explicit Calls(std::shared_ptr<const NativeParameterCalls> p):parameters_(std::move(p)){}
 AttributeCall Create(unsigned id,std::uintptr_t record,unsigned flag,unsigned variant,std::uintptr_t& out)override{return inventory::Create(id,record,flag,variant,out);}
 bool Supported(std::uintptr_t item,const ClientEquipmentCandidate& expected)const noexcept override{return parameters_->Supported(item,expected) && SupportedOwner(item);}
 AttributeCall Supplement(std::uintptr_t item,const std::array<unsigned char,8>& bytes)override{return Update(0xee6f10,item,reinterpret_cast<std::uintptr_t>(bytes.data()));}
 AttributeCall Emblems(std::uintptr_t item,const std::array<unsigned,2>& ids)override{
  __try{
   if((*reinterpret_cast<const std::uintptr_t*const*>(item))[0x114/4]!=0x169f3d0)return AttributeCall::UnsupportedSource;
   // Fresh empty sockets need no category-map rebuild. In particular, do not
   // invoke a socket setter for an ordinary item with no emblems at all.
   if(!ids[0] && !ids[1] && !*reinterpret_cast<const unsigned*>(item+0x2b2) && !*reinterpret_cast<const unsigned*>(item+0x2b6))return AttributeCall::Ok;
  }
  __except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}
  // Native setter stores both IDs and rebuilds the derived emblem attribute
  // list used by source3. This is only called on our new calculation object.
  return Update(0x169f3d0,item,reinterpret_cast<std::uintptr_t>(ids.data()));
 }
 AttributeCall SetOwner(std::uintptr_t item,std::uintptr_t actor)override{return Update(0x166f2d0,item,actor);}
 AttributeCall Destroy(std::uintptr_t item)override{return Delete(item);}
};
}
std::shared_ptr<NativeCalculationItemCalls> OpenNativeCalculationItemCalls(std::shared_ptr<const NativeParameterCalls> parameters){return parameters && Compatible()?std::make_shared<Calls>(std::move(parameters)):nullptr;}
}

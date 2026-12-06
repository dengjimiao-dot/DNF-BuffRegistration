#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeInstanceSnapshot.h"
#include "NativeInstanceProfile.h"
namespace buffreg::client::inventory {
namespace {
static_assert(sizeof(void*)==4,"A21 instances require Win32");
AttributeCall UnaryCpp(std::uintptr_t fn,std::uintptr_t self){try{reinterpret_cast<void(__thiscall*)(void*)>(fn)(reinterpret_cast<void*>(self));return AttributeCall::Ok;}catch(...){return AttributeCall::CppFailure;}}
AttributeCall Unary(std::uintptr_t fn,std::uintptr_t self)noexcept{__try{return UnaryCpp(fn,self);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}}
AttributeCall CopyCpp(std::uintptr_t target,std::uintptr_t source){try{reinterpret_cast<void(__thiscall*)(void*,const void*)>(0xef4730)(reinterpret_cast<void*>(target),reinterpret_cast<const void*>(source));return AttributeCall::Ok;}catch(...){return AttributeCall::CppFailure;}}
AttributeCall Copy(std::uintptr_t target,std::uintptr_t source)noexcept{__try{return CopyCpp(target,source);}__except(EXCEPTION_EXECUTE_HANDLER){return AttributeCall::NativeFault;}}
bool Compatible()noexcept{__try{if(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return false;for(const auto& sig:NativeInstanceSignatures)if(std::memcmp(reinterpret_cast<const void*>(sig.address),sig.bytes.data(),sig.bytes.size()))return false;return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
class Ops final:public NativeInstanceOps {
public:
 AttributeCall Construct(std::uintptr_t p)override{return Unary(0x154b880,p);}
 AttributeCall Copy(std::uintptr_t target,std::uintptr_t source)override{return ::buffreg::client::inventory::Copy(target,source);}
 AttributeCall Destroy(std::uintptr_t p)override{return Unary(0x4387d0,p);}
};
}
std::shared_ptr<NativeInstanceOps> OpenNativeInstanceOps(){return Compatible()?std::make_shared<Ops>():nullptr;}
}

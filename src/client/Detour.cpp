#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstring>
#include "Detour.h"
namespace buffreg::client {
namespace {
void Jump(unsigned char* at,std::uintptr_t to){at[0]=0xe9;const auto delta=static_cast<std::uint32_t>(to-reinterpret_cast<std::uintptr_t>(at)-5);std::memcpy(at+1,&delta,4);}
}
bool Detour::Install(std::uintptr_t address,void* callback,unsigned count){
 if(installed || count<5 || count>sizeof(original))return false;
 auto code=static_cast<unsigned char*>(VirtualAlloc(nullptr,count+5,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));if(!code)return false;
 std::shared_ptr<const void> allocation;try{allocation=std::shared_ptr<const void>(code,[](const void* page){VirtualFree(const_cast<void*>(page),0,MEM_RELEASE);});}catch(...){return false;}
 target=address;length=count;bridge=code;bridgeLease=std::move(allocation);std::memcpy(original,reinterpret_cast<void*>(target),count);std::memcpy(code,original,count);if(count==5 && original[0]==0xe9){std::int32_t relative=0;std::memcpy(&relative,original+1,4);Jump(code,target+5+relative);}
 Jump(code+count,target+count);
 DWORD ignored=0;if(!VirtualProtect(code,count+5,PAGE_EXECUTE_READ,&ignored))return false;
 FlushInstructionCache(GetCurrentProcess(),code,count+5);
 DWORD old=0;if(!VirtualProtect(reinterpret_cast<void*>(target),count,PAGE_EXECUTE_READWRITE,&old))return false;
 unsigned char patch[16];std::memset(patch,0x90,count);patch[0]=0xe9;
 // The displacement is relative to the destination site, not the temporary patch array.
 const auto relative=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(callback)-target-5);std::memcpy(patch+1,&relative,4);
 std::memcpy(reinterpret_cast<void*>(target),patch,count);installed=true;FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(target),count);
 return VirtualProtect(reinterpret_cast<void*>(target),count,old,&ignored)!=FALSE;
}
bool Detour::Restore() noexcept{
 if(!installed)return true;DWORD old=0,ignored=0;if(!VirtualProtect(reinterpret_cast<void*>(target),length,PAGE_EXECUTE_READWRITE,&old))return false;
 std::memcpy(reinterpret_cast<void*>(target),original,length);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(target),length);installed=false;
 return VirtualProtect(reinterpret_cast<void*>(target),length,old,&ignored)!=FALSE;
 // The detour and forwarding adapters share the actual bridge allocation.
}
}

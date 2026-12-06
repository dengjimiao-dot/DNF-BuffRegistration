#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeLevelModeProgram.h"
#include <array>
#include <algorithm>
#include <cstring>
namespace buffreg::client {
namespace {
static_assert(sizeof(void*)==4,"A21 Win32 only");
constexpr unsigned Size=0xa1,Origin=0x1836d50;
constexpr std::array<unsigned char,32> Hash={0x20,0xae,0x42,0xb0,0xe0,0xd4,0x5a,0xe5,0xc6,0xfc,0x8f,0xa1,0x5b,0x00,0x48,0xac,0x80,0x69,0xc9,0x3b,0x3c,0x93,0xd5,0x44,0x7c,0x4b,0xcc,0xbe,0x24,0xda,0x0a,0x39};
struct Pages {void* base=nullptr;~Pages(){if(base)VirtualFree(base,0,MEM_RELEASE);}};
void Put(unsigned char* data,unsigned at,std::uint32_t value){std::memcpy(data+at,&value,4);}
}
NativeLevelModeProgram BuildNativeLevelModeProgram(const std::vector<unsigned char>& original,const NativeLevelModeSnapshot& state,std::uintptr_t preferred){
 if(state.skills.size()>65536 || std::any_of(state.skills.begin(),state.skills.end(),[](auto id){return id>=512;}) ||
  (state.mode && !state.castKnown) || ((!state.mode || !state.castAccepted) && !state.skills.empty()) ||
  (!state.mode && state.castAccepted) || (preferred && (preferred<0x10000 || (preferred&0xffff) || preferred>0xfff00000u)))return {};
 if(original.size()!=Size)return {NativeLevelModeStatus::IncompatibleCode};
 std::array<unsigned char,32> digest{};
 if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,digest.data(),32)<0 || digest!=Hash)return {NativeLevelModeStatus::IncompatibleCode};
 const auto dataBytes=(0x200+state.skills.size()*4+0xfff)&~std::size_t(0xfff);const auto total=0x1000+dataBytes;
 auto pages=std::make_shared<Pages>();pages->base=VirtualAlloc(reinterpret_cast<void*>(preferred),total,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
 if(!pages->base)return {NativeLevelModeStatus::AllocationFailed};
 auto* code=static_cast<unsigned char*>(pages->base);const auto base=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(code)),component=base+0x1000,ids=component+0x200;
 std::memcpy(code,original.data(),Size);
 // Same native body and branches. Only substitute already-captured read inputs;
 // neither component factory nor a second RTTI/global-mode query runs here.
 code[0x10]=0xb9;Put(code,0x11,component);code[0x15]=0x90;
 const std::array<std::array<unsigned,2>,6> calls={{{3,base+0x200},{0x29,base+0x220},{0x2f,base+0x240},{0x3f,0x9eafe0},{0x83,0x19ae060},{0x9c,0x2c623e1}}};
 for(const auto& call:calls)Put(code,call[0]+1,call[1]-(base+call[0]+5));
 code[0x200]=0xb0;code[0x201]=state.mode?1:0;code[0x202]=0xc3;
 code[0x220]=0xb8;Put(code,0x221,component);code[0x225]=0xc2;code[0x226]=4;code[0x227]=0;
 code[0x240]=0xb8;Put(code,0x241,state.castAccepted?component:0);code[0x245]=0xc3;
 // This view is not a constructed game object. The original native type check
 // was resolved by capture;9EAFE0 only reads the copied vector at+1CC afterwards.
 Put(code,0x1000+0x1d0,ids);Put(code,0x1000+0x1d4,ids+static_cast<unsigned>(state.skills.size()*4));Put(code,0x1000+0x1d8,ids+static_cast<unsigned>(state.skills.size()*4));
 if(!state.skills.empty())std::memcpy(code+0x1200,state.skills.data(),state.skills.size()*4);
 DWORD old=0;if(!VirtualProtect(code,0x1000,PAGE_EXECUTE_READ,&old) || !VirtualProtect(code+0x1000,dataBytes,PAGE_READONLY,&old) || !FlushInstructionCache(GetCurrentProcess(),code,0x1000))return {NativeLevelModeStatus::ProtectionFailed};
 return {NativeLevelModeStatus::Ready,base,pages,total};
}
}

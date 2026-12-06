#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeSetCountImage.h"
#include <array>
#include <cstring>
namespace buffreg::client {
namespace {
constexpr std::uint32_t Origin=0x016a6160,ImageBytes=0x389;
constexpr std::array<unsigned char,32> CodeHash={0x1c,0x77,0xc0,0x9e,0xb9,0xa9,0xb3,0x2a,0x22,0x68,0xad,0xfc,0x7d,0xba,0x1c,0x48,0x35,0xfd,0xe7,0x24,0x78,0xfa,0xb5,0xcd,0x80,0x7f,0x78,0x6f,0x68,0xcf,0x2b,0x37};
struct CallSite {std::uint32_t offset,target;};
constexpr CallSite Calls[]={{0x31,0x2c627f3},{0x54,0x2c627f3},{0x67,0x22fc2d0},{0x78,0xacf930},{0xc1,0x2c627f3},{0xee,0x16849f0},{0xfd,0x16862c0},{0x10e,0xa96180},{0x192,0x27bc0f0},{0x19e,0x27bc160},{0x1aa,0x27bc1d0},{0x1b6,0x27bc240},{0x1c2,0x27bc390},{0x1f0,0x16849f0},{0x1fb,0x16862c0},{0x236,0x2c623e1},{0x2b2,0x2c4d110},{0x35e,0x2c627f3}};
void Put(std::vector<unsigned char>& bytes,std::uint32_t at,std::uint32_t value){std::memcpy(bytes.data()+at,&value,4);}
bool Range(std::uint32_t address,std::uint32_t size){return address>=0x10000 && address<=0xffffffff-size;}
bool Overlap(std::uint32_t a,std::uint32_t size,std::uint32_t b,std::uint32_t other){return a<b+other && b<a+size;}
}
NativeSetCountImage BuildNativeSetCountImage(const std::vector<unsigned char>& original,
 std::uint32_t base,std::uint32_t cache,std::uint32_t getter,std::uint32_t condition,std::uint32_t owner){
 if(!Range(base,ImageBytes) || !Range(cache,8) || !Range(getter,1) || cache%4 ||
    Overlap(base,ImageBytes,cache,8) || Overlap(base,ImageBytes,getter,1) || Overlap(cache,8,getter,1) ||
    Overlap(base,ImageBytes,Origin,ImageBytes))return {SetCountImageStatus::InvalidAddress,{}};
 if(condition && (!Range(condition,1) || condition==getter || Overlap(base,ImageBytes,condition,1) || Overlap(cache,8,condition,1)))return {SetCountImageStatus::InvalidAddress,{}};
 if(owner && (!Range(owner,4) || owner%4 || Overlap(base,ImageBytes,owner,4) || Overlap(cache,8,owner,4) ||
    Overlap(getter,1,owner,4) || (condition && Overlap(condition,1,owner,4))))return {SetCountImageStatus::InvalidAddress,{}};
 if(original.size()!=ImageBytes)return {SetCountImageStatus::IncompatibleCode,{}};
 std::array<unsigned char,32> digest{};
 if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),ImageBytes,digest.data(),static_cast<ULONG>(digest.size()))<0 || digest!=CodeHash)
  return {SetCountImageStatus::IncompatibleCode,{}};
 NativeSetCountImage result{SetCountImageStatus::Ready,original};auto& bytes=result.bytes;
 // Preserve instruction widths, registers and flags: same native code/branches.
 // All cache references, including every increment in the unrolled count loop,
 // address per-item/per-cast storage instead of source+12EC/12F0.
 auto memory=[&](std::uint32_t at,unsigned char modrm,std::uint32_t destination){bytes[at-Origin+1]=modrm;Put(bytes,at-Origin+2,destination);};
 memory(0x16a617d,0x05,cache); // CMP [generation],EAX
 memory(0x16a61a1,0x05,cache); // MOV [generation],EAX
 for(auto at:{0x16a6185u,0x16a6469u,0x16a64b3u})memory(at,0x05,cache+4);
 for(auto at:{0x16a647bu,0x16a6488u,0x16a6495u,0x16a64a2u})memory(at,0x0d,cache+4); // ADD [count],ECX
 // Actual native item/actor identity is unchanged. Only the two +718 source
 // lookups call the host's same-ABI mixed getter. Host must forward Original
 // slots to their original getter and keep both items and view safely held.
 for(auto at:{0x16a6340u,0x16a63d9u}){bytes[at-Origin]=0xb8;Put(bytes,at-Origin+1,getter);bytes[at-Origin+5]=0x90;}
 if(condition)for(auto at:{0x16a6367u,0x16a6423u}){bytes[at-Origin]=0xb8;Put(bytes,at-Origin+1,condition);bytes[at-Origin+5]=0x90;}
 // Registered backpack sources may have no physical owner. Read a frozen
 // caster cell only for the explicitly bound source/context; do not bind or
 // mutate the real item. Zero argument retains original worn-owner semantics.
 if(owner){memory(0x16a620f,0x3d,owner);for(auto at:{0x16a6337u,0x16a63d1u})memory(at,0x0d,owner);}
 for(const auto& site:Calls)Put(bytes,site.offset+1,site.target-(base+site.offset+5));
 // The protected-slot reader contains an absolute switch table and a byte
 // selector. Both are copied/relocated; no case may jump into original code.
 Put(bytes,0x16a62e6-Origin+3,base+0x368);
 Put(bytes,0x16a62df-Origin+3,base+0x37c);
 for(unsigned i=0;i<5;++i){std::uint32_t target=0;std::memcpy(&target,original.data()+0x368+i*4,4);Put(bytes,0x368+i*4,base+(target-Origin));}
 return result;
}
}

namespace buffreg::client {
NativeSetCountImage BuildNativeSetActivationImage(const std::vector<unsigned char>& original,std::uint32_t base,std::uint32_t getter724,std::uint32_t getter718){
 constexpr unsigned Start=0x16aa2d0,Size=0x560;
 if(!Range(base,Size) || !Range(getter724,1) || !Range(getter718,1) || original.size()!=Size)return {SetCountImageStatus::InvalidAddress,{}};
 const std::array<unsigned char,32> expected={0xbe,0xbe,0xcf,0xd4,0x11,0x52,0x7a,0x45,0x77,0xa9,0x8f,0x9c,0x09,0xa3,0x6e,0xd1,0xe0,0x99,0x0f,0x9e,0xb1,0x32,0xf8,0x2c,0x81,0x0a,0x79,0x0c,0xa4,0xc8,0xf8,0x54};std::array<unsigned char,32> actual{};
 if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,actual.data(),32)<0 || actual!=expected)return {SetCountImageStatus::IncompatibleCode,{}};
 NativeSetCountImage out{SetCountImageStatus::Ready,original};auto& b=out.bytes;
 struct Call{unsigned offset,target;};constexpr Call calls[]={{0x69,0x16a4290},{0x6f,0x1707d50},{0x7f,0x16a92d0},{0xd9,0x22fc2d0},{0xea,0xacf930},{0x1ad,0x2c4d110},{0x1fb,0x2c623e1},{0x202,0x16a9360},{0x235,0x27bc0f0},{0x241,0x27bc160},{0x24d,0x27bc1d0},{0x259,0x27bc240},{0x265,0x27bc390},{0x279,0xa96180},{0x29c,0x16862c0},{0x2e9,0x22fc2d0},{0x2fa,0xacf930},{0x36d,0xa96180},{0x3bd,0x27bc0f0},{0x3c9,0x27bc160},{0x3d5,0x27bc1d0},{0x3e1,0x27bc240},{0x3ed,0x27bc390},{0x424,0x16849f0},{0x42f,0x16862c0},{0x4a4,0x22fc2d0},{0x4b5,0xacf930},{0x4ee,0x16a6160},{0x50f,0x2c627f3}};
 for(const auto& c:calls)Put(b,c.offset+1,c.target-(base+c.offset+5));
 for(auto pair:std::array<Call,2>{{{0x164,getter724},{0x403,getter718}}}){b[pair.offset]=0xb8;Put(b,pair.offset+1,pair.target);b[pair.offset+5]=0x90;}
 for(auto pair:std::array<Call,4>{{{0x16aa4f2-Start,0x16aa7fc},{0x16aa4f9-Start,0x16aa7e8},{0x16aa67a-Start,0x16aa820},{0x16aa681-Start,0x16aa80c}}})Put(b,pair.offset+3,base+pair.target-Start);
 for(auto table:{0x16aa7e8u,0x16aa80cu})for(unsigned i=0;i<5;++i){unsigned target=0;std::memcpy(&target,original.data()+table-Start+i*4,4);Put(b,table-Start+i*4,base+target-Start);}
 return out;
}
}

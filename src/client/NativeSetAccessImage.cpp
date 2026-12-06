#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeSetAccessImage.h"
#include <array>
#include <cstring>
namespace buffreg::client {
namespace {
constexpr std::uint32_t Origin=0x16a9280,Dispatcher=0x16aa830,Size=0x192;
constexpr std::array<unsigned char,32> Hash={0x64,0x5f,0x66,0x5e,0x2d,0xd0,0xf2,0x31,0x6e,0x8c,0x65,0xe7,0x9e,0x86,0x76,0xe2,0xa7,0x59,0x96,0x50,0x75,0x31,0xb4,0xa3,0xad,0x44,0x7c,0xca,0xf0,0xb3,0x99,0x20};
struct Site{std::uint32_t offset,target;};constexpr Site Calls[]={{0x20,0x16a6160},{0x32,0x16a7340},{0x72,0x16a6160},{0x86,0x22fc2d0},{0x97,0xacf930},{0xd3,0x2c623e1},{0xf9,0x16849f0},{0x106,0x16a6160},{0x11a,0x22fc2d0},{0x12b,0xacf930},{0x162,0x2c623e1},{0x173,0x16a92d0},{0x17e,0x16a9360}};
void Put(std::vector<unsigned char>& bytes,unsigned at,std::uint32_t value){std::memcpy(bytes.data()+at,&value,4);}
bool Range(std::uint32_t at,unsigned size){return at>=0x10000 && at<=0xffffffff-size;}
bool Inside(std::uint32_t at,std::uint32_t base,unsigned size){return at>=base && at-base<size;}
bool Overlap(std::uint32_t a,unsigned n,std::uint32_t b,unsigned m){return a<b+m && b<a+n;}
}
NativeSetCountImage BuildNativeSetAccessImage(const std::vector<unsigned char>& original,
 std::uint32_t base,std::uint32_t count,std::uint32_t select){
 if(!Range(base,Size) || !Range(count,1) || !Range(select,1) || count==select ||
    Inside(count,base,Size) || Inside(select,base,Size) || Overlap(base,Size,Origin,0x170) || Overlap(base,Size,Dispatcher,0x22))
  return {SetCountImageStatus::InvalidAddress,{}};
 if(original.size()!=Size)return {SetCountImageStatus::IncompatibleCode,{}};
 std::array<unsigned char,32> digest{};
 if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,digest.data(),32)<0 || digest!=Hash)
  return {SetCountImageStatus::IncompatibleCode,{}};
 NativeSetCountImage result{SetCountImageStatus::Ready,original};auto& bytes=result.bytes;
 // Caller must first verify this real source uses the known +1BC/+1C0 methods.
 // Change only the loaded predicate target; source vtable/identity is untouched.
 bytes[9]=0xba;Put(bytes,10,base+0x170);bytes[14]=0x90;
 for(const auto& site:Calls){
  auto target=site.target;
  if(target==0x16a6160)target=count;
  else if(target==0x16a7340)target=select;
  else if(Inside(target,Origin,0x170))target=base+(target-Origin);
  else if(Inside(target,Dispatcher,0x22))target=base+0x170+(target-Dispatcher);
  Put(bytes,site.offset+1,target-(base+site.offset+5));
 }
 // Every native predicate branch, lookup, null-holder check and return remains.
 // The count callback must reuse the same item/view cache during predicates and
 // final access; selector returns an owned attribute held through consumption.
 return result;
}
}

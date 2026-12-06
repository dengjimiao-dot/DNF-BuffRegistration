#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeSlotLevelImage.h"
#include "NativeSlotLevelProfile.h"
#include <array>
#include <cstring>
namespace buffreg::client {
namespace {
constexpr unsigned Body=0x100,Normal=0xb00,BadInput=0xb10,Source3Thunk=0xc00,Capture=0xc80;
constexpr std::array<unsigned,6> Getters{0xd00,0xd80,0xe00,0xe80,0xf00,0xf80};
void Put(std::vector<unsigned char>& bytes,unsigned at,std::uint32_t value){std::memcpy(bytes.data()+at,&value,4);}
void Jump(std::vector<unsigned char>& bytes,unsigned at,unsigned target){bytes[at]=0xe9;Put(bytes,at+1,target-(at+5));}
void Thunk(std::vector<unsigned char>& bytes,unsigned offset,std::uintptr_t callback,unsigned kind,unsigned args){
 std::vector<unsigned char> code;
 // kind0 getter(frame,actor,slot), kind1 getter(frame,item), kind2 capture(frame,attr).
 if(kind==0)code={0x8b,0x44,0x24,4,0x50,0x51,0x55};
 else if(kind==1)code={0x51,0x55};
 else code={0x8b,0x44,0x24,4,0x50,0x55};
 code.push_back(0xb8);const auto immediate=code.size();code.resize(code.size()+4);std::memcpy(code.data()+immediate,&callback,4);
 code.insert(code.end(),{0xff,0xd0,0x83,0x7d,4,0,0x0f,0x85});const auto abortDelta=code.size();code.resize(code.size()+4);
 if(args)code.insert(code.end(),{0xc2,static_cast<unsigned char>(args),0});else code.push_back(0xc3);
 const auto abort=code.size();code.insert(code.end(),{0x83,0xc4,static_cast<unsigned char>(args+4),0xe9});const auto normalDelta=code.size();code.resize(code.size()+4);
 const auto local=static_cast<std::uint32_t>(abort-(abortDelta+4)),normal=static_cast<std::uint32_t>(Normal-(offset+normalDelta+4));std::memcpy(code.data()+abortDelta,&local,4);std::memcpy(code.data()+normalDelta,&normal,4);
 std::memcpy(bytes.data()+offset,code.data(),code.size());
}
}
NativeSlotLevelImage BuildNativeSlotLevelImage(const std::vector<unsigned char>& original,std::uintptr_t base,const NativeSlotLevelBindings& bindings){
 static_assert(sizeof(void*)==4,"A21 Win32 only");using namespace slotprofile;
 const std::array<std::uintptr_t,8> callbacks{bindings.main,bindings.fallback,bindings.condition,bindings.base,bindings.set,bindings.extra,bindings.source3,bindings.capture};
 if(base<0x10000 || base>0xffffe000u || (base&0xfff))return {};
 for(auto callback:callbacks)if(callback<0x10000)return {};
 if(original.size()!=Size)return {NativeSlotLevelImageCode::IncompatibleCode,{}};
 std::array<unsigned char,32> hash{};if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,hash.data(),32)<0 || hash!=Hash)return {NativeSlotLevelImageCode::IncompatibleCode,{}};
 NativeSlotLevelImage result{NativeSlotLevelImageCode::Ready,std::vector<unsigned char>(0x1000)};auto& code=result.bytes;
 const unsigned char entry[]{0x55,0x53,0x56,0x57,0x8b,0x6c,0x24,0x14,0x33,0xdb,0x89,0x5d,0xe4,0xc7,0x45,4,0,0,0,0,0xe9,0,0,0,0};std::memcpy(code.data(),entry,sizeof(entry));Put(code,21,Body-25);
 std::memcpy(code.data()+Body,original.data(),Size);
 for(const auto& row:Relatives){
  auto target=row.target;
  if(target>=Origin && target<Origin+Size)target=static_cast<std::uint32_t>(base+Body+target-Origin);
  else if(!row.call){if(target!=0x1896a85 && target!=0x1897669)return {NativeSlotLevelImageCode::IncompatibleCode,{}};target=static_cast<std::uint32_t>(base+BadInput);}
  else if(target==0x184ecd0)target=static_cast<std::uint32_t>(base+Capture);
  else if(target==0x1685650)target=static_cast<std::uint32_t>(base+Getters[5]);
  const auto at=Body+row.offset;
  if(row.length==2){const auto delta=static_cast<std::int32_t>(target-(base+at+2));if(delta < -128 || delta >127)return {NativeSlotLevelImageCode::IncompatibleCode,{}};code[at+1]=static_cast<unsigned char>(delta);}
  else Put(code,at+row.length-4,static_cast<std::uint32_t>(target-(base+at+row.length)));
 }
 for(const auto& load:Loads){const auto at=Body+load.offset;code[at]=0xb8;Put(code,at+1,static_cast<std::uint32_t>(base+Getters[load.kind]));code[at+5]=code[at+6]=code[at+7]=0x90;}
 // No original edge enters the interior of this delegated source3 region.
 Jump(code,Body+slotprofile::Source3,Source3Thunk);for(unsigned i=5;i<8;++i)code[Body+slotprofile::Source3+i]=0x90;
 Jump(code,Body+Size,Normal);const unsigned char exit[]{0x8b,0x45,4,0x5f,0x5e,0x5b,0x5d,0xc3};std::memcpy(code.data()+Normal,exit,sizeof(exit));
 code[BadInput]=0xc7;code[BadInput+1]=0x45;code[BadInput+2]=4;Put(code,BadInput+3,2);Jump(code,BadInput+7,Normal);
 for(unsigned i=0;i<6;++i)Thunk(code,Getters[i],callbacks[i],i<2?0:1,i<2?4:0);
 Thunk(code,Capture,bindings.capture,2,4);
 const unsigned char delegate[]{0x55,0xb8,0,0,0,0,0xff,0xd0,0x83,0x7d,4,0,0x0f,0x85,0,0,0,0,0xe9,0,0,0,0};std::memcpy(code.data()+Source3Thunk,delegate,sizeof(delegate));Put(code,Source3Thunk+2,static_cast<std::uint32_t>(bindings.source3));Put(code,Source3Thunk+14,Normal-(Source3Thunk+18));Put(code,Source3Thunk+19,Body+Advance-(Source3Thunk+23));
 return result;
}
}

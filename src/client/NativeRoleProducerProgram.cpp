#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeRoleProducerProgram.h"
#include "NativeRoleProducerProfile.h"
#include <cstring>
namespace buffreg::client {
namespace {
namespace p=role_producer_profile;
struct Pages{void* address=nullptr;~Pages(){if(address)VirtualFree(address,0,MEM_RELEASE);}};
void Put(unsigned char* at,unsigned offset,unsigned value){std::memcpy(at+offset,&value,4);}
bool Recognized(const std::vector<unsigned char>& seed,unsigned size,const std::array<unsigned char,32>& expected){
 if(seed.size()!=size)return false;std::array<unsigned char,32> hash{};
 return BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(seed.data()),static_cast<ULONG>(seed.size()),hash.data(),32)>=0 && hash==expected;
}
template<std::size_t R,std::size_t D,std::size_t T,std::size_t L>
void Place(unsigned char* memory,unsigned base,unsigned index,const std::vector<unsigned char>& seed,const std::array<unsigned,8>& bindings,
 const std::array<p::Relative,R>& relative,const std::array<p::Relative,D>& data,const std::array<p::Relative,T>& targets,const std::array<p::Load,L>& loads){
 const auto origin=p::Origins[index],size=p::Sizes[index],entry=base+index*0x2000;auto code=memory+index*0x2000;
 std::memcpy(code,seed.data(),size);std::memcpy(code+0x1000,seed.data()+size,0x400);
 for(const auto& row:relative){auto target=row.target;
  if(origin<=target && target<origin+size)target=entry+target-origin;
  else if(target==0x1877420)target=bindings[6];
  else if(target==0x13085b0)target=bindings[7];
  else if(target==0xc66ef0)target=base+0x6800;
  else for(unsigned i=0;i<4;++i)if(target==p::Origins[i]){target=base+i*0x2000;break;}
  Put(code,row.offset,target-entry-row.offset-4);
 }
 for(const auto& row:data)Put(code,row.offset,entry+row.target);
 for(const auto& row:targets)Put(code,row.offset,entry+row.target);
 for(const auto& row:loads){code[row.offset]=static_cast<unsigned char>(row.opcode);Put(code,row.offset+1,bindings[row.key]);code[row.offset+5]=0x90;}
}
}
NativeRoleProducerProgram BuildNativeRoleProducerProgram(const std::array<std::vector<unsigned char>,4>& seeds,const NativeRoleProducerBindings& b,std::uintptr_t preferred){
 static_assert(sizeof(void*)==4,"A21 Win32 only");
 const std::array<unsigned,8> bindings={b.owner,b.base,b.instance,b.set,b.skill,b.tail,b.row,b.managerAttribute};for(auto at:bindings)if(at<0x10000)return {};
 if(preferred && (preferred<0x10000 || (preferred&0xffff) || preferred>0xfff00000u))return {};
 if(!Recognized(seeds[0],p::SeedSizes[0],p::Hash0) || !Recognized(seeds[1],p::SeedSizes[1],p::Hash1) || !Recognized(seeds[2],p::SeedSizes[2],p::Hash2) || !Recognized(seeds[3],p::SeedSizes[3],p::Hash3))return {};
 auto pages=std::make_shared<Pages>();pages->address=VirtualAlloc(reinterpret_cast<void*>(preferred),0x8000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!pages->address)return {};
 auto code=static_cast<unsigned char*>(pages->address);const auto base=reinterpret_cast<std::uintptr_t>(code);
 Place(code,base,0,seeds[0],bindings,p::Relocations0,p::DataRefs0,p::DataTargets0,p::Loads0);
 Place(code,base,1,seeds[1],bindings,p::Relocations1,p::DataRefs1,p::DataTargets1,p::Loads1);
 Place(code,base,2,seeds[2],bindings,p::Relocations2,p::DataRefs2,p::DataTargets2,p::Loads2);
 Place(code,base,3,seeds[3],bindings,p::Relocations3,p::DataRefs3,p::DataTargets3,p::Loads3);
 std::memcpy(code+0x6800,seeds[3].data()+p::Sizes[3]+0x400,p::GateSize);
 for(const auto& row:p::GateRelocations){auto target=row.target;if(p::GateOrigin<=target && target<p::GateOrigin+p::GateSize)target=base+0x6800+target-p::GateOrigin;Put(code,0x6800+row.offset,target-base-0x6800-row.offset-4);}
 const unsigned char skip[]{0xe9,0x5f,0,0,0,0x90,0x90,0x90,0x90};std::memcpy(code+0x68c0,skip,9);
 DWORD old=0;if(!VirtualProtect(code,0x8000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),code,0x8000))return {};
 return {base,base+0x2000,base+0x4000,base+0x6000,pages};
}
}

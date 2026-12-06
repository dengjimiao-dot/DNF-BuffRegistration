#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeItemConditionImage.h"
#include <array>
#include <cstring>
namespace buffreg::client {
namespace {
constexpr unsigned Origin=0x169be40,Size=0x610,Body=0x57a;
constexpr std::array<unsigned char,32> Hash={0x79,0xc5,0xc9,0xb1,0x7a,0xd6,0x16,0x3c,0xf4,0x3,0xca,0x7e,0x92,0x10,0xb4,0x4c,0xda,0xaa,0x3b,0x3,0xa8,0xf6,0x97,0xb1,0x5d,0x6e,0xf,0x4b,0x7e,0x3b,0x9c,0x87};
struct Site{unsigned offset,target;};constexpr Site Calls[]={{0x47,0x27bacc0},{0x53,0x42b800},{0x65,0x27a7650},{0x74,0x2c5f77e},{0x90,0x2c5f77e},{0x9a,0x2c621bd},{0xb1,0x27ab200},{0x101,0x2c4d110},{0x160,0x27bc0f0},{0x16c,0x27bc160},{0x178,0x27bc1d0},{0x184,0x27bc240},{0x190,0x27bc390},{0x1a3,0x1a182f0},{0x203,0x27be090},{0x21a,0x27bc2b0},{0x22b,0x27be0c0},{0x2b7,0x2c4d110},{0x2f7,0x27bc0f0},{0x303,0x27bc160},{0x30f,0x27bc1d0},{0x31b,0x27bc240},{0x327,0x27bc390},{0x36d,0x29beef0},{0x385,0x293b470},{0x38e,0xa75750},{0x39a,0xbfbde0},{0x3c2,0x27bc0f0},{0x3ce,0x27bc160},{0x3da,0x27bc1d0},{0x3e6,0x27bc240},{0x3f2,0x27bc390},{0x416,0x19ae100},{0x444,0xee7220},{0x468,0x19e3290},{0x471,0x27c6f20},{0x4bf,0x27bc0f0},{0x4cb,0x27bc160},{0x4d7,0x27bc1d0},{0x4e3,0x27bc240},{0x4ef,0x27bc390},{0x4f9,0xee7cf0},{0x50c,0x27aa8c0},{0x527,0x1684510},{0x52e,0x164f710},{0x557,0x27aa8c0},{0x571,0x2c627f3}};
void Put(std::vector<unsigned char>& b,unsigned at,unsigned value){std::memcpy(b.data()+at,&value,4);}
bool Range(unsigned at,unsigned size){return at>=0x10000 && at<=0xffffffff-size;}
bool Overlap(unsigned a,unsigned n,unsigned b,unsigned m){return a<b+m && b<a+n;}
}
NativeSetCountImage BuildNativeItemConditionImage(const std::vector<unsigned char>& original,
 unsigned base,unsigned cache,unsigned owner){
 if(!Range(base,Size) || !Range(cache,8) || !Range(owner,1) || cache%4 || Overlap(base,Size,cache,8) ||
    Overlap(base,Size,owner,1) || Overlap(cache,8,owner,1) || Overlap(base,Size,Origin,Size))return {SetCountImageStatus::InvalidAddress,{}};
 if(original.size()!=Size)return {SetCountImageStatus::IncompatibleCode,{}};
 std::array<unsigned char,32> hash{};
 if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,hash.data(),32)<0 || hash!=Hash)return {SetCountImageStatus::IncompatibleCode,{}};
 NativeSetCountImage result{SetCountImageStatus::Ready,original};auto& b=result.bytes;
 auto cacheAt=[&](unsigned at,unsigned char mode,unsigned value){b[at-Origin+1]=mode;Put(b,at-Origin+2,value);};
 cacheAt(0x169bf02,0x05,cache);cacheAt(0x169bf17,0x05,cache);
 cacheAt(0x169bf0a,0x1d,cache+4);cacheAt(0x169c387,0x1d,cache+4);
 for(auto at:{0x169bf54u,0x169bf68u,0x169bff2u,0x169c002u,0x169c020u,0x169c0a2u,0x169c2cau}){b[at-Origin]=0xb8;Put(b,at-Origin+1,owner);b[at-Origin+5]=0x90;}
 for(const auto& site:Calls){auto target=site.target;if(target>=Origin && target<Origin+Body)target=base+(target-Origin);Put(b,site.offset+1,target-(base+site.offset+5));}
 for(auto table:{0x169c3bcu,0x169c3e0u,0x169c404u,0x169c428u})for(unsigned i=0;i<5;++i){unsigned target;std::memcpy(&target,original.data()+table-Origin+i*4,4);Put(b,table-Origin+i*4,base+target-Origin);}
 for(const auto& ref:std::array<Site,8>{{{0x169bf8d,0x169c3d0},{0x169bf94,0x169c3bc},{0x169c124,0x169c3f4},{0x169c12b,0x169c3e0},{0x169c1ef,0x169c418},{0x169c1f6,0x169c404},{0x169c2ec,0x169c43c},{0x169c2f3,0x169c428}}})Put(b,ref.offset-Origin+3,base+ref.target-Origin);
 // The original native synchronization, common-service initialization, EH scope
 // metadata and child operations stay intact. Their full runtime safety is NOT
 // implied by these four cache operands/seven owner reads being isolated.
 return result;
}
}

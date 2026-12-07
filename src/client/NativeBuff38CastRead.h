#pragma once
#include "../core/BuffSupportConfig.h"
#include "NativeBuffProfession.h"
#include <cstdint>
#include <cstddef>
#include <array>
#include <limits>
namespace buffreg::client {
using NativeBuff38IdentityBlock=bool(*)(std::uintptr_t,void*,std::size_t)noexcept;
enum class NativeBuff38CastReadCode {Target,InvalidArgument,ReadFailed,NotCurrentRole,UnsupportedActor,OtherJob,OtherGrow,OtherSkill,ChangedDuringRead};
// Caller validates this exact native build before enabling the host. No native
// function, allocation, retained pointer or game-state write occurs in this read.
// Canonical source means the original actor's active slot38, never a work clone.
inline NativeBuff38CastReadCode ReadNativeBuff38CastIdentity(NativeBuff38IdentityBlock block,std::uintptr_t actor,std::uintptr_t skill,const BuffSupport** matched=nullptr)noexcept{
 if(matched)*matched=nullptr;
 static_assert(sizeof(std::uintptr_t)==4,"A21 Win32 identity only");
 using Code=NativeBuff38CastReadCode;
 constexpr std::uintptr_t Root=0x3b3dfb8,LastCell=0x3cf0+255*4;
 if(!block || actor<0x10000 || skill<0x10000 || actor>std::numeric_limits<std::uintptr_t>::max()-LastCell-4)return Code::InvalidArgument;
 struct Observation {std::uint32_t root=0,table=0,target=0;std::array<std::uint32_t,3> methods{};std::array<std::uint32_t,5> role{};};
 const BuffSupport* selected=nullptr;
 const auto observe=[&](Observation& value)noexcept{
  if(!block(Root,&value.root,4))return Code::ReadFailed;
  if(value.root!=actor)return Code::NotCurrentRole;
  if(!block(actor,&value.table,4))return Code::ReadFailed;
  const auto* profession=BuffProfessionForTable(value.table);
  if(!profession)return Code::UnsupportedActor;
  constexpr std::uintptr_t offsets[]{0x9dc,0xcbc,0xcb8};
  for(unsigned i=0;i<3;++i)if(!block(value.table+offsets[i],&value.methods[i],4))return Code::ReadFailed;
  if(value.methods!=profession->roleMethods)return Code::UnsupportedActor;
  if(!block(actor+0x3880,value.role.data(),20))return Code::ReadFailed;
  if(!profession->MatchesJob(value.role[0]))return Code::OtherJob;
  selected=nullptr;
  bool roleSupported=false;
  for(const auto& candidate:BuffSupportConfig){
   if(!candidate.enabled || candidate.skill.jobId!=value.role[0] || candidate.specialization!=value.role[3])continue;
   roleSupported=true;
   if(!block(actor+0x3cf0+candidate.skill.skillId*4,&value.target,4))return Code::ReadFailed;
   if(value.target==skill){selected=&candidate;break;}
  }
  if(!selected && value.role[0]==3 && value.role[3]==1){
   if(!block(actor+0x3cf0+33*4,&value.target,4))return Code::ReadFailed;
   if(value.target==skill)selected=&ElementalRuneDependency;
  }
  if(!selected && value.role[3]==4){
   for(const auto* dep:{&BulletMasteryDependency,&FemaleBulletDependency,&MaleBowgunDependency,&FemaleBowgunDependency}){
    if(dep->skill.jobId!=value.role[0])continue;
    if(!block(actor+0x3cf0+dep->skill.skillId*4,&value.target,4))return Code::ReadFailed;
    if(value.target==skill){selected=dep;break;}
   }
  }
  if(!selected && value.role[0]==4 && value.role[3]==4){
   if(!block(actor+0x3cf0+123*4,&value.target,4))return Code::ReadFailed;
   if(value.target==skill)selected=&DemonForceDependency;
  }
  if(!selected && value.role[0]==11 && value.role[3]==3){
   if(!block(actor+0x3cf0+39*4,&value.target,4))return Code::ReadFailed;
   if(value.target==skill)selected=&SnakeSwordLevelDependency;
  }
  if(!selected)for(const auto& link:BuffFeatureDependencies){const auto& dep=link.dependency;
   if(dep.skill.jobId!=value.role[0] || dep.specialization!=value.role[3])continue;
   if(!block(actor+0x3cf0+dep.skill.skillId*4,&value.target,4))return Code::ReadFailed;
   if(value.target==skill){selected=&dep;break;}
  }
  if(!roleSupported)return Code::OtherGrow;
  if(!selected)return Code::OtherSkill;
  return Code::Target;
 };
 Observation first,after;const auto code=observe(first);if(code!=Code::Target)return code;
 if(observe(after)!=Code::Target || first.root!=after.root || first.table!=after.table || first.target!=after.target || first.methods!=after.methods || first.role!=after.role)return Code::ChangedDuringRead;
 if(matched)*matched=selected;
 return Code::Target;
}
// +B48 takes four stack arguments. Only its first argument is the requested
// skill ID; the second is not the effective level. Resolve the original active
// skill cell for preparation without executing a native getter or changing args.
inline NativeBuff38CastReadCode ReadNativeBuff38AcceptanceIdentity(NativeBuff38IdentityBlock block,
 std::uintptr_t actor,std::uint32_t requestedSkill,std::uintptr_t& sourceSkill)noexcept{
 using Code=NativeBuff38CastReadCode;
 sourceSkill=0;
 if(!RegistrationSkillIdEnabled(requestedSkill))return Code::OtherSkill;
 const std::uintptr_t Cell=0x3cf0+requestedSkill*4;
 if(!block || actor<0x10000 || actor>std::numeric_limits<std::uintptr_t>::max()-Cell-4)return Code::InvalidArgument;
 std::uint32_t candidate=0,accept=0,after=0;
 std::uintptr_t table=0;
 if(!block(actor,&table,4))return Code::ReadFailed;
 const auto* profession=BuffProfessionForTable(table);
 if(!profession)return Code::UnsupportedActor;
 if(!RegistrationSkillEnabled({profession->job,requestedSkill}) && !RegistrationSkillEnabled({profession->sharedJob,requestedSkill}))return Code::OtherSkill;
 const auto AcceptCell=table+0xb48;
 if(!block(actor+Cell,&candidate,4) || !block(AcceptCell,&accept,4))return Code::ReadFailed;
 if(accept!=profession->accept)return Code::UnsupportedActor;
 const BuffSupport* buff=nullptr;
 const auto code=ReadNativeBuff38CastIdentity(block,actor,candidate,&buff);
 if(code!=Code::Target)return code;
 if(buff->skill.skillId!=requestedSkill)return Code::OtherSkill;
 if(!block(AcceptCell,&after,4))return Code::ReadFailed;
 if(after!=accept)return Code::ChangedDuringRead;
 sourceSkill=candidate;
 return Code::Target;
}

// Original type7 payload is a checked MSVC vector of [skillId,effectiveLevel].
// Layout admission only; no event or game function is executed here.
inline bool ReadNativeBuff38EventIdentity(NativeBuff38IdentityBlock block,std::uintptr_t event,unsigned& level,unsigned eventType=7,unsigned skillId=38)noexcept{
 level=0;if(!block)return false;
 struct Input {std::array<std::uint32_t,7> header{};std::array<std::uint32_t,4> vector{};std::array<std::uint32_t,2> payload{};};
 const auto read=[&](Input& out)noexcept{
  constexpr auto Max=std::numeric_limits<std::uintptr_t>::max();
  if(event<0x10000 || event>Max-sizeof(out.header) || !block(event,out.header.data(),sizeof(out.header)) || out.header[0]!=eventType)return false;
  const std::uintptr_t vector=out.header[5];
  if(vector<0x10000 || vector%4 || vector>Max-sizeof(out.vector) || !block(vector,out.vector.data(),sizeof(out.vector)))return false;
  const std::uintptr_t begin=out.vector[1],end=out.vector[2],capacity=out.vector[3];
  return begin>=0x10000 && begin%4==0 && begin<=Max-8 && end==begin+8 && capacity>=end && (capacity-begin)%4==0 &&
   block(begin,out.payload.data(),sizeof(out.payload)) && out.payload[0]==skillId && out.payload[1]>0 && out.payload[1]<=0x7fffffffu;
 };
 Input first,after;if(!read(first) || !read(after) || first.header!=after.header || first.vector!=after.vector || first.payload!=after.payload)return false;
 level=first.payload[1];return true;
}
}

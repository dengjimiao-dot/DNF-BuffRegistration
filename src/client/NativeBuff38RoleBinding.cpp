#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeBuff38RoleBinding.h"
#include "../core/BuffSupportConfig.h"
#include <cstring>
#include <limits>
namespace buffreg::client {
bool ReadNativeBuff38RoleBlock(std::uintptr_t at,void* out,std::size_t size)noexcept{
 __try{std::memcpy(out,reinterpret_cast<const void*>(at),size);return true;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
namespace {
bool Utf8(const std::uint16_t* text,unsigned length,std::string& out){
 out.clear();
 for(unsigned i=0;i<length;++i){
  std::uint32_t c=text[i];
  if(c>=0xd800 && c<=0xdbff){
   if(++i>=length || text[i]<0xdc00 || text[i]>0xdfff)return false;
   c=0x10000+((c-0xd800)<<10)+(text[i]-0xdc00);
  }else if(c>=0xdc00 && c<=0xdfff)return false;
  if(c<32 || c==127)return false;
  if(c<0x80)out.push_back(static_cast<char>(c));
  else if(c<0x800){out.push_back(static_cast<char>(0xc0|(c>>6)));out.push_back(static_cast<char>(0x80|(c&0x3f)));}
  else if(c<0x10000){out.push_back(static_cast<char>(0xe0|(c>>12)));out.push_back(static_cast<char>(0x80|((c>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(c&0x3f)));}
  else{out.push_back(static_cast<char>(0xf0|(c>>18)));out.push_back(static_cast<char>(0x80|((c>>12)&0x3f)));out.push_back(static_cast<char>(0x80|((c>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(c&0x3f)));}
  if(out.size()>MaxKeyBytes)return false;
 }
 return !out.empty();
}
}
NativeBuff38RoleBinding::NativeBuff38RoleBinding(std::string realm,std::string account,NativeBuff38IdentityBlock block):realm_(std::move(realm)),account_(std::move(account)),block_(block){}
bool NativeBuff38RoleBinding::Same(const Raw& a,const Raw& b)noexcept{
 return a.job==b.job && a.grow==b.grow && a.actor==b.actor && a.namePointer==b.namePointer && a.length==b.length && a.name==b.name;
}
bool NativeBuff38RoleBinding::Capture(Raw& out)const noexcept{
 constexpr std::uintptr_t Root=0x3b3dfb8;
 out={};
 if(!block_ || !block_(Root,&out.actor,4) || out.actor<0x10000 ||
  out.actor>std::numeric_limits<std::uintptr_t>::max()-0x3894)return false;
 // Opening the editor requires a supported character, not an active cast
 // object. In town slot38 may be null; strict skill checks remain in ReadCast.
 std::uint32_t table=0;std::array<std::uint32_t,3> methods{};std::array<std::uint32_t,5> role{};
 constexpr std::uintptr_t offsets[]{0x9dc,0xcbc,0xcb8};
 if(!block_(out.actor,&table,4))return false;
 const auto* profession=BuffProfessionForTable(table);if(!profession)return false;
 for(unsigned i=0;i<3;++i)if(!block_(table+offsets[i],&methods[i],4))return false;
 if(methods!=profession->roleMethods ||
  !block_(out.actor+0x3880,role.data(),20)  )return false;
 const auto* buff=FindRegistrationBuff(role[0],role[3]);
 if(!profession->MatchesJob(role[0]) || !buff || buff->specialization!=role[3])return false;
 out.job=role[0];out.grow=role[3];
 if(
  !block_(out.actor+0x374,&out.namePointer,4) || out.namePointer<0x10000 ||
  out.namePointer>std::numeric_limits<std::uintptr_t>::max()-sizeof(out.name))return false;
 for(unsigned i=0;i<out.name.size();++i){
  if(!block_(out.namePointer+i*2,&out.name[i],2))return false;
  if(!out.name[i]){out.length=i;return i!=0;}
 }
 return false;
}
bool NativeBuff38RoleBinding::Refresh(){
 if(std::this_thread::get_id()!=thread_ || stopped_)return false;
 try{
  RegistrationProfile valid;valid.owner={realm_,account_,"namespace-validation"};valid.growType=1;
  unsigned char actual[7]{};constexpr unsigned char expected[]{0x8b,0x81,0x74,0x03,0,0,0xc3};Raw first,after;
  if(!ValidateProfile(valid).ok() || !block_ || !block_(0x18a8030,actual,7) || std::memcmp(actual,expected,7) ||
   !Capture(first) || !Capture(after) || !Same(first,after)){Invalidate();return false;}
  std::string name;if(!Utf8(first.name.data(),first.length,name)){Invalidate();return false;}
  if(!available_ || !Same(observed_,first)){
   if(epoch_==std::numeric_limits<std::uint64_t>::max()){stopped_=true;Invalidate();return false;}
   owner_={realm_,account_,std::move(name)};observed_=first;++epoch_;available_=true;
  }
  return true;
 }catch(...){Invalidate();return false;}
}
bool NativeBuff38RoleBinding::ReadCast(std::uintptr_t actor,std::uintptr_t skill,Buff38HostRole& out){
 out={};if(!Refresh() || actor!=observed_.actor || ReadNativeBuff38CastIdentity(block_,actor,skill)!=NativeBuff38CastReadCode::Target)return false;
 const BuffSupport* target=nullptr;
 if(ReadNativeBuff38CastIdentity(block_,actor,skill,&target)!=NativeBuff38CastReadCode::Target)return false;
 out={owner_,observed_.job,observed_.grow,epoch_,epoch_,target->skill.skillId};return true;
}
bool NativeBuff38RoleBinding::ReadUi(ui::UiRoleBinding& out){
 out={};if(!Refresh())return false;
 out={owner_,observed_.job,observed_.grow,epoch_};return true;
}
bool NativeBuff38RoleBinding::IsCurrent(std::uint64_t roleEpoch,std::uint64_t readEpoch){
 if(std::this_thread::get_id()!=thread_ || !available_ || !roleEpoch || roleEpoch!=epoch_ || readEpoch!=epoch_)return false;
 return Refresh() && roleEpoch==epoch_;
}
void NativeBuff38RoleBinding::Invalidate()noexcept{
 if(std::this_thread::get_id()!=thread_)return;
 available_=false;observed_={};owner_={};
}
bool NativeBuff38RoleBinding::Stop()noexcept{
 if(std::this_thread::get_id()!=thread_)return false;
 stopped_=true;Invalidate();return true;
}
}

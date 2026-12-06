#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "Win32NativeEventCalls.h"
#include <cstring>
#include <limits>
#include <stdexcept>
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;
bool Block(Ptr at,void* out,std::size_t size)noexcept{
 __try{std::memcpy(out,reinterpret_cast<const void*>(at),size);return true;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
Ptr Method(Ptr object,unsigned offset){
 if(!object)throw std::invalid_argument("Missing native event object");
 const auto table=*reinterpret_cast<const Ptr*>(object);
 if(!table)throw std::runtime_error("Missing native event virtual table");
 const auto entry=reinterpret_cast<const Ptr*>(table)[offset/4];
 if(entry<0x10000)throw std::runtime_error("Missing native event method");
 return entry;
}
Ptr Entry(Ptr explicitEntry,Ptr object,unsigned slot){
 const auto entry=explicitEntry?explicitEntry:Method(object,slot);
 if(entry<0x10000)throw std::invalid_argument("Invalid native event entry");
 return entry;
}
Ptr ItemAt(Ptr actor,unsigned slot,unsigned getter){
 return reinterpret_cast<Ptr(__thiscall*)(void*,unsigned)>(Method(actor,getter))(reinterpret_cast<void*>(actor),slot);
}
class Calls final:public NativeEventCalls {
 const Ptr original_;const std::shared_ptr<const void> bridge_;
 const std::shared_ptr<const NativeParameterCalls> items_;
 const NativeBuff38IdentityBlock block_;
 const std::function<void(const char*,unsigned,unsigned)> diagnostic_;
 const NativeSetActivityPreparation activity_;
public:
 Calls(Ptr original,std::shared_ptr<const void> bridge,std::shared_ptr<const NativeParameterCalls> items,NativeBuff38IdentityBlock block,std::function<void(const char*,unsigned,unsigned)> diagnostic,NativeSetActivityPreparation activity):original_(original),bridge_(std::move(bridge)),items_(std::move(items)),block_(block),diagnostic_(std::move(diagnostic)),activity_(std::move(activity)){}
 bool PrepareSetActivity(Ptr actor,const std::array<Ptr,32>& clones,std::array<unsigned char,32>& active)const noexcept override{try{return activity_ && activity_(actor,clones,active);}catch(...){return false;}}
 void Trace(const char* stage,unsigned code,unsigned detail)const noexcept override{try{if(diagnostic_)diagnostic_(stage,code,detail);}catch(...){}}
 bool Target(Ptr actor,Ptr event,Ptr sourceSkill,std::uint64_t revision)const noexcept override{
  const BuffSupport* buff=nullptr;
  if(!revision || ReadNativeBuff38CastIdentity(block_,actor,sourceSkill,&buff)!=NativeBuff38CastReadCode::Target)return false;
  unsigned level=0;if(!ReadNativeBuff38EventIdentity(block_,event,level,7,buff->skill.skillId) && !ReadNativeBuff38EventIdentity(block_,event,level,6,buff->skill.skillId))return false;
  return ReadNativeBuff38CastIdentity(block_,actor,sourceSkill)==NativeBuff38CastReadCode::Target;
 }
 bool Supported(Ptr item,const ClientEquipmentCandidate& expected)const noexcept override{return items_->Supported(item,expected);}
 Ptr ItemAt(Ptr actor,unsigned slot)const override{return client::ItemAt(actor,slot,0x728);}
 Ptr CountItemAt(Ptr actor,unsigned slot)const override{return client::ItemAt(actor,slot,0x718);}
 Ptr QualificationItemAt(Ptr actor,unsigned slot)const override{return client::ItemAt(actor,slot,0xa58);}
 bool ItemCondition(Ptr entry,Ptr item)const override{
  return reinterpret_cast<bool(__thiscall*)(void*)>(Entry(entry,item,0x158))(reinterpret_cast<void*>(item));
 }
 bool Qualification(Ptr entry,Ptr actor,Ptr item)const override{
  unsigned char before=0,after=0;unsigned genBefore=0,genAfter=0;
  const bool captured=entry && Block(actor+0x5f00,&before,1) && Block(0x3a5be84,&genBefore,4);
  const auto result=reinterpret_cast<bool(__thiscall*)(void*,void*)>(Entry(entry,actor,0x744))(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(item));
  if(captured && Block(actor+0x5f00,&after,1) && Block(0x3a5be84,&genAfter,4) && (before!=after || genBefore!=genAfter)){Trace("event_state_before",before,genBefore);Trace("event_state_after",after,genAfter);}
  return result;
 }
 void ItemEvent(Ptr entry,Ptr item,Ptr event)const override{
  reinterpret_cast<void(__thiscall*)(void*,void*)>(Entry(entry,item,0x238))(reinterpret_cast<void*>(item),reinterpret_cast<void*>(event));
 }
 Ptr Owner(Ptr item)const override{return reinterpret_cast<Ptr(__thiscall*)(void*)>(Method(item,0x188))(reinterpret_cast<void*>(item));}
 void Enumerate(Ptr entry,Ptr actor,Ptr event)const override{
  if(entry){unsigned char flag=0;unsigned generation=0;if(Block(actor+0x5f00,&flag,1) && Block(0x3a5be84,&generation,4))Trace("event_live",flag,generation);}
  const auto selected=entry?entry:original_;
  if(selected<0x10000)throw std::invalid_argument("Missing original event bridge");
  reinterpret_cast<void(__thiscall*)(void*,void*)>(selected)(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(event));
 }
};
std::shared_ptr<const NativeEventCalls> Make(Ptr original,std::shared_ptr<const void> bridge,std::shared_ptr<const NativeParameterCalls> items,NativeBuff38IdentityBlock block,std::function<void(const char*,unsigned,unsigned)> diagnostic={},NativeSetActivityPreparation activity={}){
 if(original<0x10000 || !bridge || !items || !block)return {};
 return std::make_shared<const Calls>(original,std::move(bridge),std::move(items),block,std::move(diagnostic),std::move(activity));
}
}
std::shared_ptr<const NativeEventCalls> MakeWin32NativeEventCalls(Ptr original,std::shared_ptr<const void> bridge,std::shared_ptr<const NativeParameterCalls> items,std::function<void(const char*,unsigned,unsigned)> diagnostic,NativeSetActivityPreparation activity){
 return Make(original,std::move(bridge),std::move(items),&Block,std::move(diagnostic),std::move(activity));
}
}

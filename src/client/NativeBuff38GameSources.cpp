#include "../core/BuffSupportConfig.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeBuff38GameSources.h"
#include <algorithm>
#include <stdexcept>
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;
using Getter=inventory::NativeWornItemGetter;
bool GetCpp(const Getter& get,Ptr actor,unsigned position,Ptr& out){try{out=get(actor,position);return true;}catch(...){return false;}}
bool Get(const Getter& get,Ptr actor,unsigned position,Ptr& out)noexcept{__try{return GetCpp(get,actor,position,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
struct Values {std::vector<inventory::NativeWornItemSnapshot> sources;};
}
NativeBuff38GameSources::NativeBuff38GameSources(NativeBuff38GameSourceServices services):services_(std::move(services)){
 if(!services_.code || !*services_.code || !services_.parameters || !services_.events || !services_.slots || !services_.roles || !services_.source3)throw std::invalid_argument("Native source reader requires actual code and call services.");
}
bool NativeBuff38GameSources::Read(Ptr actor,Ptr skill,std::uint64_t revision,const Buff38HostRole& role,Buff38NativeCastInputs& out)const{
 using namespace inventory;out={};
 if(!actor || skill<0x10000 || !revision || !FindRegistrationBuff(role.job,role.grow) || !role.roleEpoch || !role.readEpoch)return false;
 const auto& s=services_;
 auto state=s.actors.ReadNativeCall(actor,role.roleEpoch,role.readEpoch);if(state.code!=NativeActorQualificationReadCode::Ready){ReportBuff38Native(s.diagnostic,"source_actor",static_cast<unsigned>(state.code));return false;}
 ReportBuff38Native(s.diagnostic,"event_snapshot",*state.input.flag,*state.input.generation);
 Buff38NativeCastInputs next;next.equipment.actor=state.input;next.equipment.sourceSkill=skill;next.equipment.revision=revision;
 next.equipment.itemCode=s.code->item;next.equipment.qualificationCode=s.code->actor;next.equipment.parameterProgram=s.code->parameters;next.equipment.eventProgram=s.code->events;
 next.equipment.parameterCalls=s.parameters;next.equipment.eventCalls=s.events;next.equipment.nativeCodeLease=s.code;
 auto values=std::make_shared<Values>();
 const std::array<Getter,4> getters{{
  [&s](Ptr a,unsigned position){return s.parameters->ItemAt(a,position);},
  [&s](Ptr a,unsigned position){return s.parameters->CountItemAt(a,position);},
  [&s](Ptr a,unsigned position){return s.slots->FallbackAt(a,position);},
  [&s](Ptr a,unsigned position){return s.roles->RoleAt(a,position);}
 }};
 for(unsigned position=0;position<32;++position)for(const auto& getter:getters){
  Ptr item=0;if(!Get(getter,actor,position,item)){ReportBuff38Native(s.diagnostic,"source_getter",static_cast<unsigned>(&getter-getters.data()),position);return false;}if(!item)continue;
  if(std::any_of(values->sources.begin(),values->sources.end(),[&](const auto& row){return row.position==position && row.origin.item==item;}))continue;
  NativeWornItemSnapshot copied;
  const auto snapshotCode=s.equipment.SnapshotNativeWorn(position,actor,role.roleEpoch,role.readEpoch,s.attributes,s.instances,getter,copied);
  if(snapshotCode!=FeatureReadCode::Observed || copied.origin.item!=item){ReportBuff38Native(s.diagnostic,"source_snapshot",static_cast<unsigned>(snapshotCode),position);return false;}
  HeldOriginalParameterItem original;original.nativeSlot=position;original.read.item=item;original.read.nativeCallBorrowed=true;original.worn=copied;
  next.equipment.originalSources.push_back(std::move(original));values->sources.push_back(std::move(copied));
 }
 for(auto* view:{&next.worn,&next.selected}){
  view->slots.actor=view->role.actor=actor;view->slots.sourceSkill=view->role.sourceSkill=skill;view->slots.revision=view->role.revision=revision;
  view->slots.nativeCallBorrowed=view->role.nativeCallBorrowed=true;view->slots.current=view->role.current=state.input.current;
  view->slots.calls=s.slots;view->slots.source3=s.source3;view->role.calls=s.roles;view->role.inputsGuard=values;
  for(const auto& source:values->sources){
   view->slots.originals.push_back({source.origin.item,{}});
   view->role.originals.push_back({source.position,source.origin.item,source.origin.record,{},source.attributes,source.instance,true});
  }
 }
 if(!state.input.current() || !s.equipment.IsCurrent(actor,role.roleEpoch,role.readEpoch)){ReportBuff38Native(s.diagnostic,"source_changed",0);return false;}
 out=std::move(next);return true;
}
}

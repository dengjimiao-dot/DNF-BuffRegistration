#pragma once
#include "CastScope.h"
#include "core/CastEquipment.h"
namespace buffreg::client {
// Metadata only. Never keep a Workset, equipment, native allocation or lease
// alive after its calculation callback has returned.
class BuffRecordLevels {
public:
 struct Value {std::uintptr_t actor=0,source=0;SkillKey skill{};unsigned level=0;};
private:
 std::array<Value,sizeof(BuffSupportConfig)/sizeof(BuffSupportConfig[0])> values_{};
public:
 void Clear()noexcept{values_={};}
 void Forget(std::uintptr_t actor,std::uintptr_t source)noexcept{for(auto& v:values_)if(v.actor==actor && v.source==source)v={};}
 void Forget(std::uintptr_t actor,SkillKey key)noexcept{for(auto& v:values_)if(v.actor==actor && v.skill==key)v={};}
 void Remember(const Workset& work)noexcept{
  if(!work.equipment || !UsesRegisteredEquipmentEvents(work.equipment->skill))return;
  for(std::size_t i=0;i<values_.size();++i)if(BuffSupportConfig[i].skill==work.equipment->skill){values_[i]={work.actor,work.sourceSkill,work.equipment->skill,work.level};return;}
 }
 const Value* Find(std::uintptr_t actor,SkillKey key)const noexcept{for(const auto& v:values_)if(v.level && v.actor==actor && v.skill==key)return &v;return nullptr;}
};
}

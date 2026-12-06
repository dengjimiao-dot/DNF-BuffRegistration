#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "Win32NativeParameterProgram.h"
#include "NativeEquipmentParameterImage.h"
#include "NativeSetAccessImage.h"
#include "NativeItemConditionImage.h"
#include "inventory/NativeEquipmentConsumers.h"
#include <cstring>
#include <stdexcept>
namespace buffreg::client {
static_assert(sizeof(void*)==4,"A21 parameter program requires Win32");
namespace {
struct Pages {
 void* data=nullptr;
 explicit Pages(std::size_t size=0x2000):data(VirtualAlloc(nullptr,size,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)){}
 ~Pages(){if(data)VirtualFree(data,0,MEM_RELEASE);}
};
std::uintptr_t Method(std::uintptr_t object,unsigned offset){
 if(!object)throw std::runtime_error("Null original native object");
 return (*reinterpret_cast<std::uintptr_t**>(object))[offset/4];
}
void* Getter(std::uintptr_t item,unsigned offset){return reinterpret_cast<void*(__thiscall*)(void*)>(Method(item,offset))(reinterpret_cast<void*>(item));}
bool SupportedFields(std::uintptr_t item,unsigned templateId,int qualitySeed,unsigned itemSlot)noexcept {
 __try {
  if(!item || item>0xffffde00u || !templateId)return false;
  const auto* table=*reinterpret_cast<const std::uintptr_t*const*>(item);
  if(!table || table[0x28/4]!=0x11ba6d0 || table[0x144/4]!=0x166f000)return false;
  for(const auto& consumer:inventory::EquipmentConsumers)if(table[consumer.slot/4]!=consumer.address)return false;
  return *reinterpret_cast<const unsigned*>(item+0x20)==templateId &&
   *reinterpret_cast<const unsigned*>(item+0x2d0)==templateId &&
   *reinterpret_cast<const int*>(item+0x2d4)==qualitySeed &&
   *reinterpret_cast<const unsigned*>(item+0x60c)==itemSlot;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool SupportedItem(std::uintptr_t item,const ClientEquipmentCandidate& expected)noexcept {
 return expected.readSucceeded && expected.eligible && SupportedFields(item,expected.templateId,expected.qualitySeed,static_cast<unsigned>(EquippedPosition(expected.slot)));
}
class Calls final:public NativeParameterCalls {
 const std::uintptr_t original_;const std::shared_ptr<const void> hold_;
public:
 Calls(std::uintptr_t original,std::shared_ptr<const void> hold):original_(original),hold_(std::move(hold)){}
 bool WeaponKind(std::uintptr_t item,unsigned& value)const noexcept override{
  __try{
   if(!item || item>0xffffde00u || *reinterpret_cast<const unsigned*>(item+0x60c)!=12)return false;
   value=reinterpret_cast<unsigned(__thiscall*)(void*)>(0xee8d50)(reinterpret_cast<void*>(item+0x610));return value<=4;
  }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 }
 bool Supported(std::uintptr_t item,const ClientEquipmentCandidate& expected)const noexcept override{return SupportedItem(item,expected);}
 bool SupportedWorn(std::uintptr_t item,const inventory::NativeWornItemSnapshot& expected)const noexcept override{
  return expected.position<32 && expected.origin.item==item && SupportedFields(item,expected.templateId,expected.qualitySeed,expected.itemSlot);
 }
 std::uintptr_t ItemAt(std::uintptr_t actor,unsigned slot)const override {
  using Get=void*(__thiscall*)(void*,unsigned);
  return reinterpret_cast<std::uintptr_t>(reinterpret_cast<Get>(Method(actor,0xa58))(reinterpret_cast<void*>(actor),slot));
 }
 std::uintptr_t CountItemAt(std::uintptr_t actor,unsigned slot)const override {
  using Get=void*(__thiscall*)(void*,unsigned);
  return reinterpret_cast<std::uintptr_t>(reinterpret_cast<Get>(Method(actor,0x718))(reinterpret_cast<void*>(actor),slot));
 }
 bool Condition(std::uintptr_t entry,std::uintptr_t item)const override{return reinterpret_cast<bool(__thiscall*)(void*)>(entry)(reinterpret_cast<void*>(item));}
 std::uintptr_t Set(std::uintptr_t entry,std::uintptr_t item)const override{return reinterpret_cast<std::uintptr_t>(reinterpret_cast<void*(__thiscall*)(void*)>(entry)(reinterpret_cast<void*>(item)));}
 bool OriginalCondition(std::uintptr_t item)const override{return Condition(Method(item,0x158),item);}
 std::uintptr_t OriginalAttributes(std::uintptr_t item)const override{return reinterpret_cast<std::uintptr_t>(Getter(item,0x148));}
 std::uintptr_t OriginalSet(std::uintptr_t item)const override{return reinterpret_cast<std::uintptr_t>(Getter(item,0x1bc));}
 std::uintptr_t OriginalOwner(std::uintptr_t item)const override{return reinterpret_cast<std::uintptr_t>(Getter(item,0x188));}
 float Enumeration(std::uintptr_t entry,std::uintptr_t skill,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const override {
  using Call=float(__thiscall*)(void*,void*,float,unsigned,unsigned,unsigned,unsigned);
  return reinterpret_cast<Call>(entry?entry:original_)(reinterpret_cast<void*>(skill),reinterpret_cast<void*>(actor),value,column,job,id,phase);
 }
 float Item(std::uintptr_t entry,std::uintptr_t skill,std::uintptr_t item,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const override {
  using Call=float(__thiscall*)(void*,void*,void*,float,unsigned,unsigned,unsigned,unsigned);
  return reinterpret_cast<Call>(entry)(reinterpret_cast<void*>(skill),reinterpret_cast<void*>(item),reinterpret_cast<void*>(actor),value,column,job,id,phase);
 }
};
}
NativeEventProgram BuildWin32NativeEventProgram(const std::vector<unsigned char>& original){
 auto pages=std::make_shared<Pages>(0x1000);if(!pages->data)return {};
 const auto base=reinterpret_cast<std::uintptr_t>(pages->data);
 auto image=BuildNativeEquipmentEventImage(original,static_cast<std::uint32_t>(base),static_cast<std::uint32_t>(EventMixedGetterAddress()),static_cast<std::uint32_t>(EventQualificationAddress()),static_cast<std::uint32_t>(EventItemConsumerAddress()));
 if(image.status!=SetCountImageStatus::Ready || image.bytes.size()>0x1000)return {};
 std::memcpy(pages->data,image.bytes.data(),image.bytes.size());DWORD before=0;
 if(!VirtualProtect(pages->data,0x1000,PAGE_EXECUTE_READ,&before) || !FlushInstructionCache(GetCurrentProcess(),pages->data,0x1000))return {};
 return {base,pages};
}
NativeParameterProgram BuildWin32NativeParameterProgram(const std::vector<unsigned char>& enumeration,const std::vector<unsigned char>& item){
 auto pages=std::make_shared<Pages>();if(!pages->data)return {};
 const auto base=reinterpret_cast<std::uintptr_t>(pages->data);
 auto outer=BuildNativeEquipmentEnumerationImage(enumeration,static_cast<std::uint32_t>(base),static_cast<std::uint32_t>(ParameterMixedGetterAddress()),static_cast<std::uint32_t>(ParameterItemConsumerAddress()));
 auto inner=BuildNativeEquipmentItemImage(item,static_cast<std::uint32_t>(base+0x1000),static_cast<std::uint32_t>(ParameterConditionGetterAddress()),static_cast<std::uint32_t>(ParameterAttributeGetterAddress()),static_cast<std::uint32_t>(ParameterSetGetterAddress()));
 if(outer.status!=SetCountImageStatus::Ready || inner.status!=SetCountImageStatus::Ready || outer.bytes.size()>0x1000 || inner.bytes.size()>0x1000)return {};
 std::memcpy(pages->data,outer.bytes.data(),outer.bytes.size());std::memcpy(reinterpret_cast<void*>(base+0x1000),inner.bytes.data(),inner.bytes.size());
 DWORD before=0;if(!VirtualProtect(pages->data,0x2000,PAGE_EXECUTE_READ,&before) || !FlushInstructionCache(GetCurrentProcess(),pages->data,0x2000))return {};
 return {base,base+0x1000,pages};
}
namespace {
struct ItemReadState {
 const std::shared_ptr<Pages> code=std::make_shared<Pages>(0x3000);
 NativeItemConditionCache condition;NativeSetCountCache count;const std::uint32_t actor;
 ItemReadState(std::uint32_t caster,std::uint32_t generation):condition(generation),count(generation),actor(caster){}
};
}
NativeItemReadProgram BuildWin32NativeItemReadProgram(const std::vector<unsigned char>& condition,const std::vector<unsigned char>& count,
 const std::vector<unsigned char>& sets,std::uint32_t actor,std::uint32_t generation){
 if(actor<0x10000)return {};
 auto state=std::make_shared<ItemReadState>(actor,generation);if(!state->code->data)return {};
 const auto base=reinterpret_cast<std::uint32_t>(state->code->data);
 auto conditionImage=BuildNativeItemConditionImage(condition,base,reinterpret_cast<std::uint32_t>(&state->condition),static_cast<std::uint32_t>(ParameterOwnerGetterAddress()));
 auto countImage=BuildNativeSetCountImage(count,base+0x1000,reinterpret_cast<std::uint32_t>(&state->count),static_cast<std::uint32_t>(ParameterAuxiliaryGetterAddress()),static_cast<std::uint32_t>(ParameterAuxiliaryConditionAddress()),reinterpret_cast<std::uint32_t>(&state->actor));
 auto setImage=BuildNativeSetAccessImage(sets,base+0x2000,base+0x1000,static_cast<std::uint32_t>(ParameterSetSelectorAddress()));
 for(const auto* image:{&conditionImage,&countImage,&setImage})if(image->status!=SetCountImageStatus::Ready || image->bytes.size()>0x1000)return {};
 std::memcpy(reinterpret_cast<void*>(base),conditionImage.bytes.data(),conditionImage.bytes.size());
 std::memcpy(reinterpret_cast<void*>(base+0x1000),countImage.bytes.data(),countImage.bytes.size());
 std::memcpy(reinterpret_cast<void*>(base+0x2000),setImage.bytes.data(),setImage.bytes.size());
 DWORD before=0;if(!VirtualProtect(state->code->data,0x3000,PAGE_EXECUTE_READ,&before) || !FlushInstructionCache(GetCurrentProcess(),state->code->data,0x3000))return {};
 return {base,base+0x2000,state};
}
std::shared_ptr<const NativeParameterCalls> MakeWin32NativeParameterCalls(std::uintptr_t originalBridge,std::shared_ptr<const void> bridgeLease){
 if(originalBridge<0x10000 || !bridgeLease)return {};
 return std::make_shared<const Calls>(originalBridge,std::move(bridgeLease));
}
namespace {
struct EventItemReadState {
 const std::shared_ptr<Pages> code=std::make_shared<Pages>(0x2000);
 NativeItemConditionCache condition;NativeSetCountCache count;const std::uint32_t actor;
 EventItemReadState(std::uint32_t caster,std::uint32_t generation):condition(generation),count(generation),actor(caster){}
};
}
NativeEventItemReadProgram BuildWin32NativeEventItemReadProgram(const std::vector<unsigned char>& condition,
 const std::vector<unsigned char>& count,std::uint32_t actor,std::uint32_t generation){
 if(actor<0x10000)return {};
 auto state=std::make_shared<EventItemReadState>(actor,generation);if(!state->code->data)return {};
 const auto base=reinterpret_cast<std::uint32_t>(state->code->data);
 auto conditionImage=BuildNativeItemConditionImage(condition,base,reinterpret_cast<std::uint32_t>(&state->condition),static_cast<std::uint32_t>(EventOwnerGetterAddress()));
 auto countImage=BuildNativeSetCountImage(count,base+0x1000,reinterpret_cast<std::uint32_t>(&state->count),static_cast<std::uint32_t>(EventCountAuxiliaryGetterAddress()),static_cast<std::uint32_t>(EventCountConditionAddress()),reinterpret_cast<std::uint32_t>(&state->actor));
 for(const auto* image:{&conditionImage,&countImage})if(image->status!=SetCountImageStatus::Ready || image->bytes.size()>0x1000)return {};
 std::memcpy(reinterpret_cast<void*>(base),conditionImage.bytes.data(),conditionImage.bytes.size());
 std::memcpy(reinterpret_cast<void*>(base+0x1000),countImage.bytes.data(),countImage.bytes.size());DWORD before=0;
 if(!VirtualProtect(state->code->data,0x2000,PAGE_EXECUTE_READ,&before) || !FlushInstructionCache(GetCurrentProcess(),state->code->data,0x2000))return {};
 return {base,base+0x1000,state};
}

}

namespace buffreg::client {
namespace {
struct ActivationSources {std::uintptr_t actor;const std::array<std::uintptr_t,32>* clones;};
thread_local const ActivationSources* activationSources=nullptr;
std::uintptr_t ActivationItem(std::uintptr_t actor,unsigned slot,unsigned getter){
 if(activationSources && activationSources->actor==actor && slot<32 && (*activationSources->clones)[slot])return (*activationSources->clones)[slot];
 return reinterpret_cast<std::uintptr_t(__thiscall*)(void*,unsigned)>(Method(actor,getter))(reinterpret_cast<void*>(actor),slot);
}
void* __fastcall Activation724(void* actor,void*,unsigned slot){return reinterpret_cast<void*>(ActivationItem(reinterpret_cast<std::uintptr_t>(actor),slot,0x724));}
void* __fastcall Activation718(void* actor,void*,unsigned slot){return reinterpret_cast<void*>(ActivationItem(reinterpret_cast<std::uintptr_t>(actor),slot,0x718));}
bool ActivationRead(std::uintptr_t at,void* to,unsigned size)noexcept{__try{std::memcpy(to,reinterpret_cast<void*>(at),size);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool RunActivation(std::uintptr_t flagEntry,std::uintptr_t countEntry,std::uintptr_t item,unsigned generation,unsigned char& flag)noexcept{
 __try{
  const auto count=reinterpret_cast<unsigned(__thiscall*)(void*)>(countEntry)(reinterpret_cast<void*>(item));
  // Only the owned calculation object's native cache is changed. Internal
  // original metadata predicates consume exactly this final-view count.
  *reinterpret_cast<unsigned*>(item+0x12ec)=generation;*reinterpret_cast<unsigned*>(item+0x12f0)=count;
  reinterpret_cast<void(__thiscall*)(void*)>(flagEntry)(reinterpret_cast<void*>(item));flag=*reinterpret_cast<unsigned char*>(item+0x10c4);return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool RunActivations(const ActivationSources& sources,std::uintptr_t flagEntry,std::uintptr_t countEntry,NativeSetCountCache& cache,unsigned generation,std::array<unsigned char,32>& active)noexcept{
 const auto* before=activationSources;bool okay=true;
 __try{activationSources=&sources;for(unsigned i=0;i<32;++i)if((*sources.clones)[i]){cache.generation=~generation;cache.count=0;if(!RunActivation(flagEntry,countEntry,(*sources.clones)[i],generation,active[i])){okay=false;break;}}}
 __finally{activationSources=before;}return okay;
}
}
bool PrepareNativeSetActivity(std::uintptr_t actor,const std::array<std::uintptr_t,32>& clones,std::array<unsigned char,32>& active,const std::vector<unsigned char>& countSeed)noexcept{
 active={};try{
  std::vector<unsigned char> seed(0x560);unsigned generation=0;
  if(!ActivationRead(0x16aa2d0,seed.data(),static_cast<unsigned>(seed.size())) || !ActivationRead(0x3a5be84,&generation,4))return false;
  Pages pages; if(!pages.data)return false;const auto base=reinterpret_cast<unsigned>(pages.data);
  NativeSetCountCache cache(generation);const auto actorCell=static_cast<unsigned>(actor);
  auto flag=BuildNativeSetActivationImage(seed,base,reinterpret_cast<unsigned>(&Activation724),reinterpret_cast<unsigned>(&Activation718));
  auto count=BuildNativeSetCountImage(countSeed,base+0x1000,reinterpret_cast<unsigned>(&cache),reinterpret_cast<unsigned>(&Activation718),0,reinterpret_cast<unsigned>(&actorCell));
  if(flag.status!=SetCountImageStatus::Ready || count.status!=SetCountImageStatus::Ready)return false;
  std::memcpy(pages.data,flag.bytes.data(),flag.bytes.size());std::memcpy(reinterpret_cast<void*>(base+0x1000),count.bytes.data(),count.bytes.size());DWORD old=0;
  if(!VirtualProtect(pages.data,0x2000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),pages.data,0x2000))return false;
  ActivationSources sources{actor,&clones};return RunActivations(sources,base,base+0x1000,cache,generation,active);
 }catch(...){return false;}
}
}

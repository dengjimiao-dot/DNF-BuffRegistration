#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include <thread>
#include "NativeEventItemAccess.h"
namespace buffreg::client {
namespace {
using Ptr=std::uintptr_t;using ItemAt=Ptr(__cdecl*)(unsigned,unsigned);
bool Compatible()noexcept{
 const unsigned char get[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x83,0xf8,0x03,0x74,0x0c,0x83,0xf8,0x11,0x75,0x26};
 __try{return reinterpret_cast<Ptr>(GetModuleHandleW(nullptr))==0x400000 && !std::memcmp(reinterpret_cast<void*>(0x1648ba0),get,sizeof(get));}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
class Access final:public NativeEventItemAccess {
 const Ptr actor_,skill_,expected_;const std::uint64_t revision_;const ClientEquipmentCandidate selected_;const std::thread::id thread_=std::this_thread::get_id();
 const std::shared_ptr<const NativeParameterCalls> calls_;const std::function<bool()> current_;const ItemAt get_;
 bool Allowed(Ptr a,Ptr s,std::uint64_t r)const{return a==actor_ && s==skill_ && r==revision_ && std::this_thread::get_id()==thread_ && IsNativeEventItemReadAllowed(a,s,r) && current_();}
 Ptr PeekCpp(Ptr a,Ptr s,std::uint64_t r)const{
  try{if(!Allowed(a,s,r))return 0;const auto item=get_(selected_.nativeList,static_cast<unsigned>(selected_.position));
   if(item!=expected_ || !Allowed(a,s,r) || !calls_->Supported(item,selected_) || !Allowed(a,s,r))return 0;return item;
  }catch(...){return 0;}
 }
public:
 Access(Ptr a,Ptr s,std::uint64_t r,ClientEquipmentCandidate selected,Ptr expected,std::shared_ptr<const NativeParameterCalls> calls,std::function<bool()> current,ItemAt get):actor_(a),skill_(s),expected_(expected),revision_(r),selected_(selected),calls_(std::move(calls)),current_(std::move(current)),get_(get){}
 bool Matches(Ptr a,Ptr s,std::uint64_t r,const ClientEquipmentCandidate& selected,Ptr expected)const noexcept override{
  return a==actor_ && s==skill_ && r==revision_ && expected==expected_ && selected.slot==selected_.slot && selected.templateId==selected_.templateId && selected.qualitySeed==selected_.qualitySeed && selected.place==selected_.place && selected.nativeList==selected_.nativeList && selected.position==selected_.position && selected.readSucceeded && selected.eligible;
 }
 Ptr Peek(Ptr a,Ptr s,std::uint64_t r)const noexcept override{__try{return PeekCpp(a,s,r);}__except(EXCEPTION_EXECUTE_HANDLER){return 0;}}
};
std::shared_ptr<const NativeEventItemAccess> Make(Ptr a,Ptr s,std::uint64_t r,const ClientEquipmentCandidate& selected,Ptr expected,std::shared_ptr<const NativeParameterCalls> calls,std::function<bool()> current,ItemAt get){
 const auto slot=EquippedPosition(selected.slot);const bool place=ValidClientEquipmentSource(selected.slot,selected.place,selected.nativeList,selected.position);
 if(a<0x10000 || s<0x10000 || !r || expected<0x10000 || !calls || !current || !get || !place || selected.position<0 || slot<0 || slot>=32 || !selected.eligible || !selected.readSucceeded)return {};
 return std::make_shared<const Access>(a,s,r,selected,expected,std::move(calls),std::move(current),get);
}
}
std::shared_ptr<const NativeEventItemAccess> OpenNativeInventoryEventAccess(Ptr a,Ptr s,std::uint64_t r,const ClientEquipmentCandidate& selected,Ptr expected,std::shared_ptr<const NativeParameterCalls> calls,std::function<bool()> current){return Compatible()?Make(a,s,r,selected,expected,std::move(calls),std::move(current),reinterpret_cast<ItemAt>(0x1648ba0)):nullptr;}
}

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeDragRead.h"
#include "NativeDragReadSignatures.h"
#include <array>
#include <atomic>
#include <cstring>
#include <limits>
#include <thread>
namespace buffreg::client::inventory {
namespace {
using ItemAt=void*(__cdecl*)(unsigned,unsigned);using DragItem=void*(__cdecl*)();
bool Block(const void* at,void* out,std::size_t size)noexcept{__try{std::memcpy(out,at,size);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool LookupCpp(ItemAt call,unsigned list,unsigned slot,void** out){try{*out=call(list,slot);return true;}catch(...){return false;}}
bool Lookup(ItemAt call,unsigned list,unsigned slot,void** out)noexcept{__try{return LookupCpp(call,list,slot,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool DragCpp(DragItem call,void** out){try{*out=call();return true;}catch(...){return false;}}
bool DragLookup(DragItem call,void** out)noexcept{__try{return DragCpp(call,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool Compatible()noexcept{__try{if(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return false;for(const auto& sig:DragReadSignatures)if(std::memcmp(reinterpret_cast<const void*>(sig.address),sig.bytes,sig.size))return false;return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
struct Input {std::uintptr_t manager=0;unsigned mode=0;std::array<unsigned,3> payload{};};
bool Capture(void** managerSlot,const unsigned* modeSlot,Input& value)noexcept{
 if(!Block(managerSlot,&value.manager,4)||!Block(modeSlot,&value.mode,4))return false;
 if(!value.manager||value.manager>std::numeric_limits<std::uintptr_t>::max()-0x9070)return false;
 return Block(reinterpret_cast<const void*>(value.manager+0x9064),value.payload.data(),12);
}
bool Same(const Input& a,const Input& b){return a.manager==b.manager&&a.mode==b.mode&&a.payload==b.payload;}
}
struct NativeDragReader::Impl {
 const std::thread::id thread=std::this_thread::get_id();const NativeReadValidation validate;
 void** const manager;const unsigned* const mode;const ItemAt itemAt;const DragItem dragItem;const std::uintptr_t infoGetter,recordGetter;std::atomic<bool> disabled{false};
 Impl(NativeReadValidation f,void** m,const unsigned* d,ItemAt a,std::uintptr_t i,std::uintptr_t r,DragItem drag):validate(std::move(f)),manager(m),mode(d),itemAt(a),dragItem(drag),infoGetter(i),recordGetter(r){}
};
NativeDragReader::NativeDragReader(std::unique_ptr<Impl> p):impl_(std::move(p)){}
NativeDragReader::~NativeDragReader()=default;
std::unique_ptr<NativeDragReader> OpenNativeDragReader(NativeReadValidation validate){
 if(!validate||!Compatible())return {};
 return std::make_unique<NativeDragReader>(std::make_unique<NativeDragReader::Impl>(std::move(validate),reinterpret_cast<void**>(0x3a5c9b8),reinterpret_cast<const unsigned*>(0x3bab318),reinterpret_cast<ItemAt>(0x1648ba0),0x11ba6d0,0x166e880,reinterpret_cast<DragItem>(0x16f00a0)));
}
NativeDragReadCode NativeDragReader::Read(std::uint64_t epoch,std::uint64_t token,NativeDragObservation& output){
 auto& p=*impl_;if(p.disabled.load())return NativeDragReadCode::Disabled;
 if(std::this_thread::get_id()!=p.thread)return NativeDragReadCode::WrongThread;

 auto current=[&]{return !p.disabled.load() && ValidateNativeRead(p.validate,epoch,token);};
 if(!current())return NativeDragReadCode::StaleContext;
 Input before;if(!Capture(p.manager,p.mode,before))return NativeDragReadCode::NativeFailure;
 if(before.mode!=2)return NativeDragReadCode::NotDragging;
 // Native16F00A0 selector: worn2/6/12/23 share the actor getter; bag3 -> C9BC,
 // costume7 -> C9D0(list1), pet13 -> C9D4(list7). Other sources stay excluded.
 const auto tag=before.payload[0],id=before.payload[1],position=before.payload[2];
 unsigned list=0;bool positionAllowed=false;
 switch(tag){
 case 2:case 6:case 12:case 23:list=3;positionAllowed=position<24 || position==25;break;
 case 3:list=0;positionAllowed=position>=3 && position<=64;break;
 case 7:list=1;positionAllowed=position<=209;break;
 case 13:list=7;positionAllowed=position<=139;break;
 default:return NativeDragReadCode::UnsupportedSource;
 }
 if(!id||id>0x7fffffffu||!positionAllowed)return NativeDragReadCode::InvalidPayload;
 void* dragged=nullptr;if(!DragLookup(p.dragItem,&dragged))return current()?NativeDragReadCode::NativeFailure:NativeDragReadCode::StaleContext;
 if(!current())return NativeDragReadCode::StaleContext;if(!dragged)return NativeDragReadCode::NoItem;
 void* raw=nullptr;if(!Lookup(p.itemAt,list,position,&raw))return current()?NativeDragReadCode::NativeFailure:NativeDragReadCode::StaleContext;
 if(!current())return NativeDragReadCode::StaleContext;if(!raw)return NativeDragReadCode::NoItem;
 if(raw!=dragged)return NativeDragReadCode::SourceMismatch;
 const auto item=reinterpret_cast<std::uintptr_t>(raw);std::uintptr_t table=0,info=0,record=0;unsigned observedId=0,mirror=0;
 if(item>std::numeric_limits<std::uintptr_t>::max()-0x2d4||!Block(raw,&table,4)||!table||table>std::numeric_limits<std::uintptr_t>::max()-0x154||!Block(reinterpret_cast<const void*>(table+0x28),&info,4)||!Block(reinterpret_cast<const void*>(table+0x150),&record,4))return NativeDragReadCode::NativeFailure;
 if(info!=p.infoGetter||record!=p.recordGetter)return NativeDragReadCode::UnsupportedObject;
 if(!Block(reinterpret_cast<const void*>(item+0x20),&observedId,4)||!Block(reinterpret_cast<const void*>(item+0x2d0),&mirror,4))return NativeDragReadCode::NativeFailure;
 if(observedId!=id||mirror!=id)return NativeDragReadCode::TemplateMismatch;
 void* again=nullptr;void* draggedAgain=nullptr;Input after;unsigned finalId=0,finalMirror=0;
 if(!Lookup(p.itemAt,list,position,&again)||!DragLookup(p.dragItem,&draggedAgain)||!Capture(p.manager,p.mode,after)||!Block(reinterpret_cast<const void*>(item+0x20),&finalId,4)||!Block(reinterpret_cast<const void*>(item+0x2d0),&finalMirror,4))return current()?NativeDragReadCode::NativeFailure:NativeDragReadCode::StaleContext;
 if(!current())return NativeDragReadCode::StaleContext;
 if(again!=raw||draggedAgain!=dragged||!Same(before,after)||observedId!=finalId||mirror!=finalMirror)return NativeDragReadCode::ChangedDuringRead;
 output={tag,list,position,id,epoch,token};return NativeDragReadCode::Observed;
}
void NativeDragReader::Disable()noexcept{impl_->disabled.store(true);}
}

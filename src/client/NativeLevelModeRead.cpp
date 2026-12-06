#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "NativeLevelModeRead.h"
#include <thread>
#include <cstring>
#include <limits>
#include <algorithm>
namespace buffreg::client {
namespace {
static_assert(sizeof(void*)==4,"A21 mode reader is Win32 only");
using ModeFn=unsigned char(__cdecl*)();using CastFn=void*(__cdecl*)(void*,long,void*,void*,int);
bool Block(std::uintptr_t at,void* out,std::size_t count)noexcept{if(!at || at>std::numeric_limits<std::uintptr_t>::max()-count)return false;__try{std::memcpy(out,reinterpret_cast<const void*>(at),count);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool ModeCpp(ModeFn fn,bool& out){try{out=fn()!=0;return true;}catch(...){return false;}}
bool Mode(ModeFn fn,bool& out)noexcept{__try{return ModeCpp(fn,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool CastCpp(CastFn fn,std::uintptr_t raw,std::uintptr_t& out){try{out=reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<void*>(raw),0,reinterpret_cast<void*>(0x395e7a0),reinterpret_cast<void*>(0x396b7dc),0));return true;}catch(...){return false;}}
bool Cast(CastFn fn,std::uintptr_t raw,std::uintptr_t& out)noexcept{__try{return CastCpp(fn,raw,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool PinCpp(const NativeModeRetain& retain,std::uintptr_t raw,NativeModeReadPin& out){try{out=retain(raw);return true;}catch(...){return false;}}
bool Pin(const NativeModeRetain& retain,std::uintptr_t raw,NativeModeReadPin& out)noexcept{__try{return PinCpp(retain,raw,out);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool Compatible()noexcept{
 const unsigned char mode[]={0xa0,0x39,0xd7,0xa3,0x03,0xc3};
 const unsigned char caller[]={0x53,0x8b,0xd9,0xe8,0x48,0x0b,0xaa,0xff,0x84,0xc0,0x0f,0x84,0x8a,0x00,0x00,0x00,0x8b,0x0d,0xb8,0xc9,0xa5,0x03,0x6a,0x00,0x68,0xdc,0xb7,0x96,0x03,0x68,0xa0,0xe7,0x95,0x03,0x6a,0x00,0x68,0x15,0x03,0x00,0x00,0xe8,0x72,0xf3,0xac,0x00,0x50,0xe8,0xe6,0xca,0x42,0x01,0x83,0xc4,0x14,0x85,0xc0,0x74,0x5f,0x56,0x57,0x8b,0xc8,0xe8,0x4c,0x42,0x1b,0xff,0x8b,0xf8,0x8b,0x4f,0x04,0x8b,0x47,0x08,0x2b,0xc1,0xc1,0xf8,0x02,0x33,0xf6,0x85,0xc0,0x74,0x41,0x3b,0xf0,0x73,0x41,0x8b,0x0c,0xb1,0x81,0xf9,0x00,0x02,0x00,0x00,0x73,0x36,0x83,0xbc,0x8b,0xf0,0x3c,0x00,0x00,0x00,0x74,0x18,0x81,0xf9,0x00,0x02,0x00,0x00,0x73,0x24,0x8b,0x8c,0x8b,0xf0,0x3c,0x00,0x00,0x6a,0x01,0x6a,0x01,0xe8,0x88,0x72,0x17,0x00,0x8b,0x4f,0x04,0x8b,0x47,0x08,0x2b,0xc1,0x46,0xc1,0xf8,0x02,0x3b,0xf0,0x72,0xc3,0x5f,0x5e,0x5b,0xc3,0xe8,0xf0,0xb5,0x42,0x01};
 const unsigned char manager[]={0x55,0x8b,0xec,0x56,0x57,0x8b,0x7d,0x08,0x8d,0x04,0xbf,0x8d,0x34,0x81,0x8d,0x86,0xfc,0x00,0x00,0x00,0x85,0xc0,0x74,0x1e,0x8b,0x50,0x04,0x8b,0x40,0x08,0x3b,0xd0,0x74,0x14,0x2b,0xc2,0xc1,0xf8,0x02,0x85,0xc0,0x75,0x05,0xe8,0xc1,0xc2,0x95,0x00,0x8b,0x12,0x85,0xd2,0x75,0x47,0x8b,0x96,0xf0,0x47,0x00,0x00,0x8b,0x86,0xf4,0x47,0x00,0x00,0x3b,0xd0,0x75,0x27,0x51,0x57,0xe8,0xd3,0x77,0x0b,0x00,0x83,0xc4,0x08,0x8d,0x4d,0x08,0x51,0x8d,0x8e,0xec,0x47,0x00,0x00,0x89,0x45,0x08,0xe8,0x8e,0xa0,0x8e,0xff,0x8b,0x55,0x08,0x5f,0x8b,0xc2,0x5e,0x5d,0xc2,0x04,0x00,0x2b,0xc2,0xc1,0xf8,0x02,0x85,0xc0,0x75,0x05,0xe8,0x76,0xc2,0x95,0x00,0x8b,0x12,0x5f,0x8b,0xc2,0x5e,0x5d,0xc2,0x04,0x00};const unsigned char cast[]={0x6a,0x24,0x68,0x38,0x92,0x95,0x03,0xe8,0x4a,0x2b,0x01,0x00,0x8b,0x75,0x08,0x85};
 __try{return reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))==0x400000 && !std::memcmp(reinterpret_cast<const void*>(0x12d78a0),mode,sizeof(mode)) && !std::memcmp(reinterpret_cast<const void*>(0x1836d50),caller,sizeof(caller)) && !std::memcmp(reinterpret_cast<const void*>(0x23060f0),manager,sizeof(manager)) && !std::memcmp(reinterpret_cast<const void*>(0x2c6386a),cast,sizeof(cast));}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
struct Header {std::uintptr_t proxy=0,begin=0,end=0;bool operator==(const Header& b)const{return proxy==b.proxy && begin==b.begin && end==b.end;}};
bool Valid(const Header& h){return h.end>=h.begin && !(h.begin&3) && !(h.end&3) && (h.end-h.begin)/4<=65536 && (h.begin==h.end || h.begin>=0x10000);}
struct Cached {std::uintptr_t manager=0,source=0,first=0,second=0;Header primary,secondary;bool operator==(const Cached& b)const{return manager==b.manager && source==b.source && first==b.first && second==b.second && primary==b.primary && secondary==b.secondary;}};
NativeModeReadCode Existing(std::uintptr_t* root,Cached& c){
 if(!Block(reinterpret_cast<std::uintptr_t>(root),&c.manager,4))return NativeModeReadCode::NativeFailure;
 if(!c.manager)return NativeModeReadCode::UncachedComponent;
 constexpr auto index=0x315u*20u;
 if(c.manager>0xffffffffu-index-0x4800)return NativeModeReadCode::InvalidSource;
 if(!Block(c.manager+index+0xfc,&c.primary,sizeof(Header)))return NativeModeReadCode::NativeFailure;
 if(!Valid(c.primary))return NativeModeReadCode::InvalidSource;
 if(c.primary.begin!=c.primary.end && !Block(c.primary.begin,&c.first,4))return NativeModeReadCode::NativeFailure;
 if(c.first){c.source=c.first;return NativeModeReadCode::Ready;}
 if(!Block(c.manager+index+0x47ec,&c.secondary,sizeof(Header)))return NativeModeReadCode::NativeFailure;
 if(!Valid(c.secondary))return NativeModeReadCode::InvalidSource;
 if(c.secondary.begin!=c.secondary.end && !Block(c.secondary.begin,&c.second,4))return NativeModeReadCode::NativeFailure;
 c.source=c.second;return c.source?NativeModeReadCode::Ready:NativeModeReadCode::UncachedComponent;
}
}
struct NativeLevelModeReader::Impl {
 const std::thread::id thread=std::this_thread::get_id();inventory::NativeReadValidation validate;NativeModeRetain retain;std::uintptr_t* root;ModeFn mode;CastFn cast;
 Impl(inventory::NativeReadValidation v,NativeModeRetain p,std::uintptr_t* r,ModeFn m,CastFn c):validate(std::move(v)),retain(std::move(p)),root(r),mode(m),cast(c){}
};
NativeLevelModeReader::NativeLevelModeReader(std::unique_ptr<Impl> p):impl_(std::move(p)){}
NativeLevelModeReader::~NativeLevelModeReader()=default;
NativeModeCapture NativeLevelModeReader::Capture(std::uint64_t role,std::uint64_t read){return CaptureImpl(role,read,false);}
NativeModeCapture NativeLevelModeReader::CaptureNativeCall(std::uint64_t role,std::uint64_t read){return CaptureImpl(role,read,true);}
NativeModeCapture NativeLevelModeReader::CaptureImpl(std::uint64_t role,std::uint64_t read,bool borrowed){
 auto& p=*impl_;if(p.thread!=std::this_thread::get_id())return {NativeModeReadCode::WrongThread,{}};
 auto current=[&]{return inventory::ValidateNativeRead(p.validate,role,read);};
 if(!current())return {NativeModeReadCode::StaleContext,{}};
 try{
  bool enabled=false;if(!Mode(p.mode,enabled))return {NativeModeReadCode::NativeFailure,{}};
  if(!current())return {NativeModeReadCode::StaleContext,{}};
  NativeLevelModeSnapshot snapshot;snapshot.mode=enabled;
  if(!enabled){bool again=false;if(!Mode(p.mode,again))return {NativeModeReadCode::NativeFailure,{}};if(again || !current())return {NativeModeReadCode::SourceChanged,{}};return {NativeModeReadCode::Ready,std::move(snapshot)};}
  Cached initial;const auto found=Existing(p.root,initial);if(found!=NativeModeReadCode::Ready)return {found,{}};
  if(!p.retain && !borrowed)return {NativeModeReadCode::UnownedComponent,{}};
  NativeModeReadPin pin;
  if(p.retain){if(!Pin(p.retain,initial.source,pin))return {NativeModeReadCode::NativeFailure,{}};
   if(pin.component!=initial.source || !pin.guard)return {NativeModeReadCode::UnownedComponent,{}};}

  auto same=[&]{bool now=false;Cached c;return current() && Mode(p.mode,now) && now && Existing(p.root,c)==NativeModeReadCode::Ready && c==initial;};
  if(!same())return {NativeModeReadCode::SourceChanged,{}};
  std::uintptr_t converted=0;if(!Cast(p.cast,initial.source,converted))return {NativeModeReadCode::NativeFailure,{}};
  if(!same())return {NativeModeReadCode::SourceChanged,{}};
  snapshot.castKnown=true;snapshot.castAccepted=converted!=0;
  if(!converted)return {NativeModeReadCode::Ready,std::move(snapshot)};
  if(converted>0xfffffe00u)return {NativeModeReadCode::InvalidSource,{}};
  Header first;if(!Block(converted+0x1cc,&first,sizeof(first)))return {NativeModeReadCode::NativeFailure,{}};
  if(!Valid(first))return {NativeModeReadCode::InvalidSource,{}};
  const auto count=(first.end-first.begin)/4;snapshot.skills.resize(count);std::vector<std::uint32_t> second(count);
  if(count && !Block(first.begin,snapshot.skills.data(),count*4))return {NativeModeReadCode::NativeFailure,{}};
  if(!same())return {NativeModeReadCode::SourceChanged,{}};
  Header after;if(!Block(converted+0x1cc,&after,sizeof(after)))return {NativeModeReadCode::NativeFailure,{}};
  if(!(after==first))return {NativeModeReadCode::SourceChanged,{}};
  if(count && !Block(after.begin,second.data(),count*4))return {NativeModeReadCode::NativeFailure,{}};
  if(second!=snapshot.skills || !same())return {NativeModeReadCode::SourceChanged,{}};
  Header finalHeader;if(!Block(converted+0x1cc,&finalHeader,sizeof(finalHeader)))return {NativeModeReadCode::NativeFailure,{}};
  if(!(finalHeader==first))return {NativeModeReadCode::SourceChanged,{}};
  if(std::any_of(snapshot.skills.begin(),snapshot.skills.end(),[](auto id){return id>=512;}))return {NativeModeReadCode::InvalidSource,{}};
  return {NativeModeReadCode::Ready,std::move(snapshot)};
 }catch(const std::bad_alloc&){return {NativeModeReadCode::OutOfMemory,{}};}catch(...){return {NativeModeReadCode::NativeFailure,{}};}
}
std::unique_ptr<NativeLevelModeReader> OpenNativeLevelModeReader(inventory::NativeReadValidation v,NativeModeRetain p){
 if(!v || !Compatible())return {};return std::make_unique<NativeLevelModeReader>(std::make_unique<NativeLevelModeReader::Impl>(std::move(v),std::move(p),reinterpret_cast<std::uintptr_t*>(0x3a5c9b8),reinterpret_cast<ModeFn>(0x12d78a0),reinterpret_cast<CastFn>(0x2c6386a)));
}
}

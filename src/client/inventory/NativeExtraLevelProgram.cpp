#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeExtraLevelProgram.h"
#include "NativeExtraLevelProfile.h"
#include "NativeEnchantLevelProfile.h"
#include "NativeSource3LevelCollector.h"
#include <array>
#include <atomic>
#include <cstring>
#include <new>
#include <thread>
namespace buffreg::client::inventory {
namespace {
static_assert(sizeof(void*)==4,"A21 Win32 only");
constexpr unsigned Body=0x100,Normal=0x500,Invalid=0x530,Consume=0x600,Mode=0x650,FrameBase=0xa0;
struct Context {
 NativeAttributeSnapshotter* snapshots=nullptr;NativeExtraLevelProgram program;ExtraLevelInput input;
 std::vector<NativeAttributeSnapshot> attributes;NativeAttributeSnapshot pending;std::uintptr_t pendingSource=0;
};
#pragma warning(push)
#pragma warning(disable:4324) // Intentional native-frame alignment; STL size differs by configuration.
struct alignas(16) Block {
 std::array<unsigned char,FrameBase> native{};Context* context=nullptr;
 unsigned status=static_cast<unsigned>(ExtraLevelCode::Continue);Context owned;Block* next=nullptr;
};
#pragma warning(pop)
static_assert(offsetof(Block,context)==FrameBase && offsetof(Block,status)==FrameBase+4,"Native private frame");
struct ActiveCall{std::atomic<std::size_t>& count;explicit ActiveCall(std::atomic<std::size_t>& c):count(c){++count;}~ActiveCall(){--count;}};
struct Pages{void* base=nullptr;~Pages(){if(base)VirtualFree(base,0,MEM_RELEASE);}};
void Put(unsigned char* p,unsigned off,std::uint32_t value){std::memcpy(p+off,&value,4);}
Block& From(void* frame){return *reinterpret_cast<Block*>(static_cast<unsigned char*>(frame)-FrameBase);}
unsigned Set(Block& b,ExtraLevelCode code){return b.status=static_cast<unsigned>(code);}
bool Accept(Block& block,AttributeCapture& result){
 if(result.code==AttributeCaptureCode::Ready && result.snapshot)return true;
 Set(block,result.code==AttributeCaptureCode::NativeFault?ExtraLevelCode::NativeFault:ExtraLevelCode::CaptureFailed);return false;
}
unsigned __stdcall CaptureMode(void* frame,std::uintptr_t source,unsigned tag)noexcept {
 auto& b=From(frame);auto& c=*b.context;
 try{
  if(c.pending || c.pendingSource)return Set(b,ExtraLevelCode::InvalidSequence);
  auto copy=c.snapshots->CaptureModeAdjusted(source,c.input.item,tag);
  if(!Accept(b,copy))return b.status;
  c.pendingSource=source;c.pending=std::move(copy.snapshot);return Set(b,ExtraLevelCode::Captured);
 }catch(...){return Set(b,ExtraLevelCode::CaptureFailed);}
}
unsigned __stdcall CaptureAttribute(void* frame,std::uintptr_t source)noexcept {
 auto& b=From(frame);auto& c=*b.context;
 try{
  if(c.pending || c.pendingSource){
   if(!c.pending || c.pendingSource!=source)return Set(b,ExtraLevelCode::InvalidSequence);
   c.attributes.push_back(std::move(c.pending));c.pendingSource=0;return Set(b,ExtraLevelCode::Captured);
  }
  // Original184ECD0 accepts nullptr as no contribution. Do not construct a
  // replacement empty attribute and do not change native map-miss semantics.
  if(!source)return b.status;
  auto copy=c.snapshots->Capture(source);if(!Accept(b,copy))return b.status;
  c.attributes.push_back(std::move(copy.snapshot));return Set(b,ExtraLevelCode::Captured);
 }catch(...){return Set(b,ExtraLevelCode::CaptureFailed);}
}
enum class CallCode{Returned,CppFailure,NativeFault};
CallCode InvokeCpp(std::uintptr_t entry,void* frame,unsigned& result){try{result=reinterpret_cast<unsigned(__cdecl*)(void*)>(entry)(frame);return CallCode::Returned;}catch(...){return CallCode::CppFailure;}}
CallCode Invoke(std::uintptr_t entry,void* frame,unsigned& result)noexcept{__try{return InvokeCpp(entry,frame,result);}__except(EXCEPTION_EXECUTE_HANDLER){return CallCode::NativeFault;}}
}
namespace {
template<class RelativeRows,class JumpRows,class SelectorRows>
NativeExtraLevelProgram BuildLevelProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred,unsigned Origin,unsigned Size,const std::array<unsigned char,32>& Hash,const RelativeRows& Relatives,const JumpRows& Jumps,const SelectorRows& Selectors,bool enchant){
 if(original.size()!=Size)return {ExtraProgramCode::IncompatibleCode};
 std::array<unsigned char,32> hash{};
 if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,hash.data(),32)<0 || hash!=Hash)return {ExtraProgramCode::IncompatibleCode};
 if(preferred && (preferred<0x10000 || (preferred&0xffff) || preferred>0xfff00000u))return {};
 auto pages=std::make_shared<Pages>();pages->base=VirtualAlloc(reinterpret_cast<void*>(preferred),0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!pages->base)return {ExtraProgramCode::AllocationFailed};
 auto code=static_cast<unsigned char*>(pages->base);const auto base=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(code));
 const auto capture=reinterpret_cast<std::uintptr_t>(&CaptureAttribute),mode=reinterpret_cast<std::uintptr_t>(&CaptureMode);
 const unsigned char entry[]{0x55,0x53,0x56,0x57,0x8b,0x6c,0x24,0x14,0x8b,0x5d,0xf0,0xe9,0,0,0,0};std::memcpy(code,entry,sizeof(entry));if(enchant)code[9]=0x75;Put(code,12,Body-16);
 std::memcpy(code+Body,original.data(),Size);
 for(const auto& row:Relatives){
  std::uint32_t target=row.target;
  if(target>=Origin && target<Origin+Size)target=base+Body+target-Origin;
  else if(!row.call){
   if(enchant){if(target==0x18975dd)target=base+0x310;else if(target==0x18975d4)target=base+0x300;else return {ExtraProgramCode::IncompatibleCode};}
   else if(target==Origin+Size || target==Origin+Size+3)target=base+Normal;
   else if(target==0x1896a85)target=base+Invalid;else return {ExtraProgramCode::IncompatibleCode};
  }
  else if(target==0x184ecd0)target=base+Consume;
  else if(target==0x16c8530)target=base+Mode;
  const auto at=Body+row.offset;
  if(row.length==2){
   const auto delta=static_cast<std::int32_t>(target-(base+at+2));
   if(delta < -128 || delta > 127)return {ExtraProgramCode::IncompatibleCode};
   code[at+1]=static_cast<unsigned char>(delta);
  }else Put(code,at+row.length-4,target-(base+at+row.length));
 }
 for(unsigned index=0;index<Jumps.size();++index){
  const unsigned table=0x900+index*0x40,selector=table+0x18;
  Put(code,Body+Jumps[index].instruction+3,base+table);
  for(unsigned i=0;i<5;++i)Put(code,table+i*4,base+Body+Jumps[index].targets[i]-Origin);
  Put(code,Body+Selectors[index].instruction+3,base+selector);std::memcpy(code+selector,Selectors[index].values.data(),13);
 }
 code[Body+Size]=0xe9;Put(code,Body+Size+1,Normal-(Body+Size+5));
 const unsigned char exit[]{0x8b,0x45,4,0x5f,0x5e,0x5b,0x5d,0xc3};std::memcpy(code+Normal,exit,sizeof(exit));
 code[Invalid]=0xc7;code[Invalid+1]=0x45;code[Invalid+2]=4;Put(code,Invalid+3,static_cast<unsigned>(ExtraLevelCode::InvalidSequence));code[Invalid+7]=0xe9;Put(code,Invalid+8,Normal-(Invalid+12));
 // stdcall callbacks return the cumulative status. All failed captures leave
 // before any later producer stage. The prefix owns no native temporaries.
 const unsigned char consume[]{0x8b,0x44,0x24,4,0x50,0x55,0xb8,0,0,0,0,0xff,0xd0,0x83,0xf8,7,0x73,3,0xc2,4,0,0x83,0xc4,8,0xe9,0,0,0,0};
 std::memcpy(code+Consume,consume,sizeof(consume));Put(code,Consume+7,static_cast<std::uint32_t>(capture));Put(code,Consume+25,Normal-(Consume+29));
 const unsigned char transform[]{0x8b,0x44,0x24,8,0x50,0x8b,0x44,0x24,8,0x50,0x55,0xb8,0,0,0,0,0xff,0xd0,0x83,0xf8,7,0x73,3,0xc2,8,0,0x83,0xc4,12,0xe9,0,0,0,0};
 std::memcpy(code+Mode,transform,sizeof(transform));Put(code,Mode+12,static_cast<std::uint32_t>(mode));Put(code,Mode+30,Normal-(Mode+34));
 if(enchant){
  // Original short exit cannot reach the shared bridge after relocation.
  // A nearby long-jump island preserves its signed8-bit displacement.
  code[0x300]=0xe9;Put(code,0x301,0x700-(0x300+5));
  code[0x310]=0xe9;Put(code,0x311,Normal-(0x310+5));
  // The original source leaves ESI=attribute and jumps to the shared consumer
  // outside the copied fragment. Rejoin only that original consumption step.
  const unsigned char common[]{0x8b,0x4d,0xec,0x56,0xe8,0,0,0,0,0xe9,0,0,0,0};
  std::memcpy(code+0x700,common,sizeof(common));Put(code,0x705,Consume-(0x700+9));Put(code,0x70a,Normal-(0x700+14));
 }
 DWORD old=0;if(!VirtualProtect(code,0x1000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),code,0x1000))return {ExtraProgramCode::ProtectionFailed};
 return {ExtraProgramCode::Ready,base,capture,mode,pages,0x1000};
}
}
NativeExtraLevelProgram BuildNativeExtraLevelProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred){
 using namespace extraprofile;return BuildLevelProgram(original,preferred,Origin,Size,Hash,Relatives,Jumps,Selectors,false);
}
NativeExtraLevelProgram BuildNativeEnchantLevelProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred){
 using namespace enchantprofile;return BuildLevelProgram(original,preferred,Origin,Size,Hash,Relatives,Jumps,Selectors,true);
}
struct NativeExtraLevelCollector::State {
 const std::thread::id owner=std::this_thread::get_id();NativeExtraLevelProgram program;NativeAttributeSnapshotter& snapshots;
 Block* quarantine=nullptr;std::atomic<std::size_t> count{0},active{0};std::atomic<bool> disabled{false},closed{false};
 State(NativeExtraLevelProgram p,NativeAttributeSnapshotter& s):program(std::move(p)),snapshots(s){if(!program)disabled=true;}
 bool OnOwner()const noexcept{return owner==std::this_thread::get_id();}
 void Quarantine(std::unique_ptr<Block>& b)noexcept{disabled=true;b->next=quarantine;quarantine=b.release();++count;}
};
NativeExtraLevelCollector::NativeExtraLevelCollector(NativeExtraLevelProgram program,NativeAttributeSnapshotter& snapshots):state_(std::make_unique<State>(std::move(program),snapshots)){}
NativeExtraLevelCollector::~NativeExtraLevelCollector(){Stop();}
ExtraLevelCapture NativeExtraLevelCollector::Capture(const ExtraLevelInput& input){
 auto& s=*state_;
 if(!s.OnOwner())return {ExtraLevelCode::WrongThread,{}};
 if(s.closed)return {ExtraLevelCode::Closed,{}};
 if(s.disabled)return {ExtraLevelCode::Disabled,{}};
 if(!input.item || !input.actor || ((!input.itemLease || !input.actorLease) && !input.nativeCallBorrowed))return {ExtraLevelCode::InvalidInput,{}};
 const auto owner=s.snapshots.Diagnostic();if(owner.disabled){s.disabled=true;return {ExtraLevelCode::Disabled,{}};}if(owner.closed)return {ExtraLevelCode::Closed,{}};
 auto block=std::unique_ptr<Block>(new(std::nothrow) Block);if(!block)return {ExtraLevelCode::AllocationFailed,{}};
 block->context=&block->owned;block->owned.snapshots=&s.snapshots;block->owned.program=s.program;block->owned.input=input;
 Put(block->native.data(),FrameBase-0x10,static_cast<std::uint32_t>(input.item));Put(block->native.data(),FrameBase-0x14,static_cast<std::uint32_t>(input.actor));
 ActiveCall active(s.active);unsigned result=static_cast<unsigned>(ExtraLevelCode::NativeFault);const auto call=Invoke(s.program.entry,block->native.data()+FrameBase,result);
 if(call!=CallCode::Returned || result==static_cast<unsigned>(ExtraLevelCode::NativeFault)){s.Quarantine(block);return {call==CallCode::CppFailure?ExtraLevelCode::ProducerCppFailure:ExtraLevelCode::NativeFault,{}};}
 const auto code=static_cast<ExtraLevelCode>(result);
 if((code==ExtraLevelCode::Continue || code==ExtraLevelCode::Captured) && (block->owned.pending || block->owned.pendingSource))return {ExtraLevelCode::InvalidSequence,{}};
 if(code==ExtraLevelCode::Captured && !block->owned.attributes.empty())return {code,std::move(block->owned.attributes)};
 if(code==ExtraLevelCode::Continue && block->owned.attributes.empty())return {code,{}};
 if(code==ExtraLevelCode::AllocationFailed || code==ExtraLevelCode::CaptureFailed || code==ExtraLevelCode::InvalidSequence)return {code,{}};
 s.Quarantine(block);return {ExtraLevelCode::NativeFault,{}};
}
bool NativeExtraLevelCollector::Stop()noexcept{auto& s=*state_;if(!s.OnOwner() || s.disabled || s.count.load() || s.active.load())return false;s.closed=true;s.program={};return true;}
ExtraLevelDiagnostic NativeExtraLevelCollector::Diagnostic()const noexcept{const auto& s=*state_;return {s.count.load(),s.active.load(),s.disabled.load(),s.closed.load()};}

struct NativeSource3LevelCollector::State {
 struct Bundle {
  ExtraLevelInput input;ExtraLevelCapture extra,enchant;TitleLevelCapture title;
  std::vector<NativeLevelSource> sources;Bundle* next=nullptr;
 };
 const std::thread::id owner=std::this_thread::get_id();
 NativeExtraLevelCollector extra;NativeTitleLevelCollector title;NativeExtraLevelCollector enchant;
 std::atomic<std::size_t> active{0},count{0};std::atomic<bool> disabled{false},closed{false};Bundle* quarantine=nullptr;
 State(NativeExtraLevelProgram a,NativeTitleLevelProgram b,NativeExtraLevelProgram c,NativeAttributeSnapshotter& s):extra(a,s),title(b,s),enchant(c,s){if(!a || !b || !c)disabled=true;}
 bool OnOwner()const noexcept{return owner==std::this_thread::get_id();}
 void Quarantine(std::unique_ptr<Bundle>& b)noexcept{disabled=true;b->next=quarantine;quarantine=b.release();++count;}
};
NativeSource3LevelCollector::NativeSource3LevelCollector(NativeExtraLevelProgram extra,NativeTitleLevelProgram title,NativeExtraLevelProgram enchant,NativeAttributeSnapshotter& snapshots):state_(std::make_unique<State>(std::move(extra),std::move(title),std::move(enchant),snapshots)){}
NativeSource3LevelCollector::~NativeSource3LevelCollector(){Stop();}
Source3LevelCapture NativeSource3LevelCollector::Capture(const ExtraLevelInput& input){
 auto& s=*state_;
 if(!s.OnOwner())return {Source3LevelCode::WrongThread};
 if(s.closed)return {Source3LevelCode::Closed};if(s.disabled)return {Source3LevelCode::Disabled};
 if(!input.item || !input.actor || ((!input.itemLease || !input.actorLease) && !input.nativeCallBorrowed))return {Source3LevelCode::InvalidInput};
 auto bundle=std::unique_ptr<State::Bundle>(new(std::nothrow) State::Bundle);if(!bundle)return {Source3LevelCode::AllocationFailed};
 bundle->input=input;ActiveCall active(s.active);Source3Stage stage=Source3Stage::Extra;
 static_assert(static_cast<unsigned>(ExtraLevelCode::ProducerCppFailure)==9 && static_cast<unsigned>(TitleLevelCode::ProducerCppFailure)==9 && static_cast<unsigned>(ExtraLevelCode::NativeFault)==10 && static_cast<unsigned>(TitleLevelCode::NativeFault)==10,"Shared failure categories");
 auto failed=[&](unsigned code){
  // Both native faults and unknown native C++ unwinds retain the complete
  // invocation, including successfully prepared earlier stage attributes.
  if(code==9 || code==10){s.Quarantine(bundle);return Source3LevelCapture{Source3LevelCode::NativeFault,stage,code};}
  return Source3LevelCapture{Source3LevelCode::StageFailed,stage,code};
 };
 try{
  bundle->extra=s.extra.Capture(input);
  if(bundle->extra.code!=ExtraLevelCode::Continue && bundle->extra.code!=ExtraLevelCode::Captured)return failed(static_cast<unsigned>(bundle->extra.code));
  for(const auto& attr:bundle->extra.attributes)bundle->sources.push_back(NativeLevelSource::Attribute(attr));
  stage=Source3Stage::Title;bundle->title=s.title.Capture({input.item,input.actor,input.itemLease,input.actorLease,input.nativeCallBorrowed});
  if(bundle->title.code==TitleLevelCode::SkipRemainder)return {Source3LevelCode::Ready,Source3Stage::None,0,true,std::move(bundle->sources)};
  if(bundle->title.code!=TitleLevelCode::Continue && bundle->title.code!=TitleLevelCode::Captured)return failed(static_cast<unsigned>(bundle->title.code));
  if(bundle->title.rows)bundle->sources.push_back(NativeLevelSource::Rows(bundle->title.rows.address+0x568,bundle->title.rows.lease));
  stage=Source3Stage::Enchant;bundle->enchant=s.enchant.Capture(input);
  if(bundle->enchant.code!=ExtraLevelCode::Continue && bundle->enchant.code!=ExtraLevelCode::Captured)return failed(static_cast<unsigned>(bundle->enchant.code));
  for(const auto& attr:bundle->enchant.attributes)bundle->sources.push_back(NativeLevelSource::Attribute(attr));
  return {Source3LevelCode::Ready,Source3Stage::None,0,false,std::move(bundle->sources)};
 }catch(const std::bad_alloc&){return {Source3LevelCode::StageFailed,stage,static_cast<unsigned>(ExtraLevelCode::AllocationFailed)};}catch(...){return failed(static_cast<unsigned>(ExtraLevelCode::ProducerCppFailure));}
}
bool NativeSource3LevelCollector::Stop()noexcept{
 auto& s=*state_;if(!s.OnOwner() || s.disabled || s.active.load() || s.count.load())return false;
 const auto a=s.extra.Diagnostic(),c=s.enchant.Diagnostic();const auto b=s.title.Diagnostic();
 if(a.disabled || b.disabled || c.disabled || a.active || b.active || c.active || a.quarantined || b.quarantined || c.quarantined)return false;
 if(!s.extra.Stop() || !s.title.Stop() || !s.enchant.Stop())return false;s.closed=true;return true;
}
Source3LevelDiagnostic NativeSource3LevelCollector::Diagnostic()const noexcept{const auto& s=*state_;return {s.count.load(),s.active.load(),s.disabled.load(),s.closed.load()};}
}

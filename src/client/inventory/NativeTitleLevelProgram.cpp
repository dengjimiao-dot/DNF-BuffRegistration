#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeTitleLevelProgram.h"
#include "NativeTitleLevelProfile.h"
#include <atomic>
#include <array>
#include <cstring>
#include <new>
#include <thread>
namespace buffreg::client::inventory {
namespace {
static_assert(sizeof(void*)==4,"A21 Win32 only");
constexpr unsigned Body=0x100,Normal=0x500,Skip=0x510,AllocFail=0x520,Bridge=0x600,FrameBase=0xa0;
struct Context {NativeAttributeSnapshotter* snapshots=nullptr;NativeTitleLevelProgram program;TitleLevelInput input;AttributeCapture captured;};
#pragma warning(push)
#pragma warning(disable:4324) // Intentional native-frame alignment.
struct alignas(16) Block {
    std::array<unsigned char,FrameBase> native{};
    Context* context=nullptr;
    unsigned status=static_cast<unsigned>(TitleLevelCode::Continue);
    Context owned;
    Block* next=nullptr;
};
#pragma warning(pop)
static_assert(offsetof(Block,context)==FrameBase && offsetof(Block,status)==FrameBase+4,"Native private frame layout");
struct ActiveCall {std::atomic<std::size_t>& count;explicit ActiveCall(std::atomic<std::size_t>& value):count(value){++count;}~ActiveCall(){--count;}};
struct Pages {void* base=nullptr;~Pages(){if(base)VirtualFree(base,0,MEM_RELEASE);}};
void Put(unsigned char* code,unsigned offset,std::uint32_t value){std::memcpy(code+offset,&value,4);}
unsigned __stdcall CaptureRows(void* nativeFrame,std::uintptr_t vector)noexcept {
    auto frame=static_cast<unsigned char*>(nativeFrame);
    auto block=reinterpret_cast<Block*>(frame-FrameBase);
    auto& context=*block->context;
    try{
        context.captured=context.snapshots->CaptureLevelRows(vector);
        block->status=static_cast<unsigned>(context.captured.code==AttributeCaptureCode::Ready && context.captured.snapshot?TitleLevelCode::Captured:
            context.captured.code==AttributeCaptureCode::NativeFault?TitleLevelCode::NativeFault:TitleLevelCode::CaptureFailed);
    }catch(...){block->status=static_cast<unsigned>(TitleLevelCode::CaptureFailed);}
    return block->status;
}
enum class CallCode {Returned,CppFailure,NativeFault};
CallCode InvokeCpp(std::uintptr_t entry,void* frame,unsigned& result) {
    try{result=reinterpret_cast<unsigned(__cdecl*)(void*)>(entry)(frame);return CallCode::Returned;}
    catch(...){return CallCode::CppFailure;}
}
CallCode Invoke(std::uintptr_t entry,void* frame,unsigned& result)noexcept {
    __try{return InvokeCpp(entry,frame,result);}__except(EXCEPTION_EXECUTE_HANDLER){return CallCode::NativeFault;}
}
}
NativeTitleLevelProgram BuildNativeTitleLevelProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred){
    using namespace titleprofile;
    if(original.size()!=Size)return {TitleProgramCode::IncompatibleCode};
    std::array<unsigned char,32> hash{};
    if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,hash.data(),32)<0 || hash!=Hash)return {TitleProgramCode::IncompatibleCode};
    if(preferred && (preferred<0x10000 || (preferred&0xffff) || preferred>0xfff00000u))return {};
    auto pages=std::make_shared<Pages>();pages->base=VirtualAlloc(reinterpret_cast<void*>(preferred),0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(!pages->base)return {TitleProgramCode::AllocationFailed};
    auto code=static_cast<unsigned char*>(pages->base);const auto base=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(code));
    const auto callback=reinterpret_cast<std::uintptr_t>(&CaptureRows);
    // cdecl(frame): preserve the caller's registers while the native fragment
    // uses an independent heap frame. No original parent SEH frame is faked.
    const unsigned char entry[]{0x55,0x53,0x56,0x57,0x8b,0x6c,0x24,0x14,0x8b,0x75,0xf0,0xe9,0,0,0,0};
    std::memcpy(code,entry,sizeof(entry));Put(code,12,Body-16);
    std::memcpy(code+Body,original.data(),Size);
    for(const auto& row:Relatives){
        std::uint32_t target=row.target;
        if(target>=Origin && target<Origin+Size)target=base+Body+target-Origin;
        else if(!row.call){
            if(target==0x189739d)target=base+Normal;
            else if(target==0x18975dd)target=base+Skip;
            else if(target==0x1897669)target=base+AllocFail;
            else return {TitleProgramCode::IncompatibleCode};
        }else if(target==0x184ea50)target=base+Bridge;
        const auto at=Body+row.offset;
        if(row.length==2)code[at+1]=static_cast<unsigned char>(target-(base+at+2));
        else Put(code,at+row.length-4,target-(base+at+row.length));
    }
    for(unsigned index=0;index<2;++index){
        const unsigned table=0x900+index*0x40,selector=table+0x18;
        Put(code,Body+Jumps[index].instruction+3,base+table);
        for(unsigned i=0;i<5;++i)Put(code,table+i*4,base+Body+Jumps[index].targets[i]-Origin);
        Put(code,Body+Selectors[index].instruction+3,base+selector);
        std::memcpy(code+selector,Selectors[index].values.data(),13);
    }
    code[Body+Size]=0xe9;Put(code,Body+Size+1,Normal-(Body+Size+5));
    const unsigned char exit[]{0x8b,0x45,0x04,0x5f,0x5e,0x5b,0x5d,0xc3};std::memcpy(code+Normal,exit,sizeof(exit));
    for(auto pair:{std::array<unsigned,2>{Skip,static_cast<unsigned>(TitleLevelCode::SkipRemainder)},std::array<unsigned,2>{AllocFail,static_cast<unsigned>(TitleLevelCode::AllocationFailed)}}){
        code[pair[0]]=0xc7;code[pair[0]+1]=0x45;code[pair[0]+2]=4;Put(code,pair[0]+3,pair[1]);code[pair[0]+7]=0xe9;Put(code,pair[0]+8,Normal-(pair[0]+12));
    }
    // Capture callback is stdcall(frame,vector). Its native fault exit skips
    // speculative producer cleanup and retains the entire frame for diagnosis.
    const unsigned char bridge[]{0x8b,0x44,0x24,0x04,0x50,0x55,0xb8,0,0,0,0,0xff,0xd0,0x83,0xf8,10,0x74,3,0xc2,4,0,0x83,0xc4,8,0xe9,0,0,0,0};
    std::memcpy(code+Bridge,bridge,sizeof(bridge));Put(code,Bridge+7,static_cast<std::uint32_t>(callback));Put(code,Bridge+25,Normal-(Bridge+29));
    DWORD old=0;if(!VirtualProtect(code,0x1000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),code,0x1000))return {TitleProgramCode::ProtectionFailed};
    return {TitleProgramCode::Ready,base,callback,pages,0x1000};
}
struct NativeTitleLevelCollector::State {
    const std::thread::id owner=std::this_thread::get_id();NativeTitleLevelProgram program;
    NativeAttributeSnapshotter& snapshots;
    Block* quarantine=nullptr;
    std::atomic<std::size_t> count{0},active{0};std::atomic<bool> disabled{false},closed{false};
    State(NativeTitleLevelProgram p,NativeAttributeSnapshotter& s):program(std::move(p)),snapshots(s){if(!program)disabled=true;}
    bool OnOwner()const noexcept{return owner==std::this_thread::get_id();}
    void Quarantine(std::unique_ptr<Block>& block)noexcept {disabled=true;block->next=quarantine;quarantine=block.release();++count;}
    // Quarantined blocks intentionally remain alive, including input and code
    // leases and any captured result. Never guess native cleanup after a fault.
};
NativeTitleLevelCollector::NativeTitleLevelCollector(NativeTitleLevelProgram program,NativeAttributeSnapshotter& snapshots):state_(std::make_unique<State>(std::move(program),snapshots)){}
NativeTitleLevelCollector::~NativeTitleLevelCollector(){Stop();}
TitleLevelCapture NativeTitleLevelCollector::Capture(const TitleLevelInput& input){
    auto& state=*state_;
    if(!state.OnOwner())return {TitleLevelCode::WrongThread,{}};
    if(state.closed)return {TitleLevelCode::Closed,{}};
    if(state.disabled)return {TitleLevelCode::Disabled,{}};
    if(!input.item || !input.actor || ((!input.itemLease || !input.actorLease) && !input.nativeCallBorrowed))return {TitleLevelCode::InvalidInput,{}};
    const auto owner=state.snapshots.Diagnostic();
    if(owner.disabled){state.disabled=true;return {TitleLevelCode::Disabled,{}};}
    if(owner.closed)return {TitleLevelCode::Closed,{}};
    auto block=std::unique_ptr<Block>(new(std::nothrow) Block);
    if(!block)return {TitleLevelCode::AllocationFailed,{}};
    block->context=&block->owned;block->owned.snapshots=&state.snapshots;block->owned.program=state.program;block->owned.input=input;
    Put(block->native.data(),FrameBase-0x10,static_cast<std::uint32_t>(block->owned.input.item));Put(block->native.data(),FrameBase-0x14,static_cast<std::uint32_t>(block->owned.input.actor));
    ActiveCall active(state.active);
    unsigned result=static_cast<unsigned>(TitleLevelCode::NativeFault);
    const auto call=Invoke(state.program.entry,block->native.data()+FrameBase,result);
    if(call!=CallCode::Returned || result==static_cast<unsigned>(TitleLevelCode::NativeFault)){
        state.Quarantine(block);return {call==CallCode::CppFailure?TitleLevelCode::ProducerCppFailure:TitleLevelCode::NativeFault,{}};
    }
    const auto code=static_cast<TitleLevelCode>(result);
    if(code==TitleLevelCode::Captured && block->owned.captured.code==AttributeCaptureCode::Ready && block->owned.captured.snapshot)
        return {code,std::move(block->owned.captured.snapshot)};
    if(code==TitleLevelCode::Continue || code==TitleLevelCode::SkipRemainder || code==TitleLevelCode::AllocationFailed || code==TitleLevelCode::CaptureFailed)return {code,{}};
    state.Quarantine(block);return {TitleLevelCode::NativeFault,{}};
}
bool NativeTitleLevelCollector::Stop()noexcept {
    auto& state=*state_;if(!state.OnOwner() || state.disabled || state.count.load() || state.active.load())return false;
    state.closed=true;state.program={};return true;
}
TitleLevelDiagnostic NativeTitleLevelCollector::Diagnostic()const noexcept {const auto& s=*state_;return {s.count.load(),s.active.load(),s.disabled.load(),s.closed.load()};}
}

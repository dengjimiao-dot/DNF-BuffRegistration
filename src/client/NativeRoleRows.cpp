#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "NativeRoleRows.h"
#include "NativeRoleRowProfile.h"
#include <atomic>
#include <cstring>
#include <new>
#include <thread>
namespace buffreg::client {
namespace {
constexpr unsigned Origin=0x1877420,Size=0x16a;
struct Pages{void* address=nullptr;~Pages(){if(address)VirtualFree(address,0,MEM_RELEASE);}};
void Put(unsigned char* p,unsigned offset,unsigned value){std::memcpy(p+offset,&value,4);}
}
NativeRoleRowProgram BuildNativeRoleRowProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred){
 static_assert(sizeof(void*)==4,"A21 Win32 only");
 if(original.size()!=Size || (preferred && (preferred<0x10000 || (preferred&0xffff) || preferred>0xfff00000u)))return {};
 std::array<unsigned char,32> hash{};if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,const_cast<unsigned char*>(original.data()),Size,hash.data(),32)<0 || hash!=role_rows_profile::Hash)return {};
 const unsigned char target[]{0x8d,0x8e,0x04,0x5f,0,0};if(std::memcmp(original.data()+0x12f,target,6))return {};
 auto pages=std::make_shared<Pages>();pages->address=VirtualAlloc(reinterpret_cast<void*>(preferred),0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!pages->address)return {};
 auto code=static_cast<unsigned char*>(pages->address);const auto base=reinterpret_cast<std::uintptr_t>(code);std::memcpy(code,original.data(),Size);
 for(const auto& row:role_rows_profile::Calls){const auto at=row.target>=Origin && row.target<Origin+Size?base+row.target-Origin:row.target;Put(code,row.offset+1,at-base-row.offset-5);}
 Put(code,0x55+3,base+0x170);Put(code,0xcc+3,base+0x1a0);
 for(unsigned i=0;i<5;++i){Put(code,0x170+i*4,base+role_rows_profile::First[i]-Origin);Put(code,0x1a0+i*4,base+role_rows_profile::Second[i]-Origin);}
 Put(code,0x4e+3,base+0x184);Put(code,0xc5+3,base+0x1b4);std::memcpy(code+0x184,role_rows_profile::FirstSelector.data(),13);std::memcpy(code+0x1b4,role_rows_profile::SecondSelector.data(),13);
 const unsigned char direct[]{0x8b,0xce,0x90,0x90,0x90,0x90};std::memcpy(code+0x12f,direct,6);
 DWORD old=0;if(!VirtualProtect(code,0x1000,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),code,0x1000))return {};
 return {base,pages};
}
struct NativeRoleRows::State {
 struct Frame {NativeRoleRowProgram program;inventory::NativeAttributeSnapshot output;Frame* next=nullptr;};
 const std::thread::id owner=std::this_thread::get_id();NativeRoleRowProgram program;inventory::NativeAttributeSnapshotter& snapshots;
 std::unique_ptr<Frame> pending;Frame* quarantine=nullptr;std::atomic<std::size_t> active{0},count{0};std::atomic<bool> hasPending{false},disabled{false},closed{false};
 State(NativeRoleRowProgram p,inventory::NativeAttributeSnapshotter& s):program(std::move(p)),snapshots(s){if(!program)disabled=true;}
 NativeRoleRowCode Check()const noexcept {if(std::this_thread::get_id()!=owner)return NativeRoleRowCode::WrongThread;if(closed)return NativeRoleRowCode::Closed;if(disabled)return NativeRoleRowCode::Disabled;if(active.load())return NativeRoleRowCode::InvalidStage;return NativeRoleRowCode::Ready;}
 static NativeRoleRowCode InvokeCpp(Frame* frame,unsigned job,unsigned skill,int amount){try{reinterpret_cast<void(__thiscall*)(void*,unsigned,unsigned,int)>(frame->program.entry)(reinterpret_cast<void*>(frame->output.address+0x568),job,skill,amount);return NativeRoleRowCode::Ready;}catch(...){return NativeRoleRowCode::CppFailure;}}
 static NativeRoleRowCode Invoke(Frame* frame,unsigned job,unsigned skill,int amount)noexcept{__try{return InvokeCpp(frame,job,skill,amount);}__except(EXCEPTION_EXECUTE_HANDLER){return NativeRoleRowCode::NativeFault;}}
 void Quarantine()noexcept{disabled=true;pending->next=quarantine;quarantine=pending.release();hasPending=false;++count;}
};
NativeRoleRows::NativeRoleRows(NativeRoleRowProgram p,inventory::NativeAttributeSnapshotter& s):state_(std::make_unique<State>(std::move(p),s)){}
NativeRoleRows::~NativeRoleRows(){Stop();}
NativeRoleRowCode NativeRoleRows::Begin(){
 auto& s=*state_;const auto check=s.Check();if(check!=NativeRoleRowCode::Ready)return check;if(s.pending)return NativeRoleRowCode::InvalidStage;
 auto frame=std::unique_ptr<State::Frame>(new(std::nothrow) State::Frame);if(!frame)return NativeRoleRowCode::AllocationFailed;
 struct Active{std::atomic<std::size_t>& c;explicit Active(std::atomic<std::size_t>& v):c(v){++c;}~Active(){--c;}} active(s.active);
 auto captured=s.snapshots.CreateDefault();if(captured.code!=inventory::AttributeCaptureCode::Ready || !captured.snapshot){if(captured.code==inventory::AttributeCaptureCode::NativeFault){s.disabled=true;return NativeRoleRowCode::NativeFault;}return NativeRoleRowCode::CaptureFailed;}
 frame->program=s.program;frame->output=std::move(captured.snapshot);s.pending=std::move(frame);s.hasPending=true;return NativeRoleRowCode::Ready;
}
NativeRoleRowCode NativeRoleRows::Append(unsigned job,unsigned skill,int amount){
 auto& s=*state_;const auto check=s.Check();if(check!=NativeRoleRowCode::Ready)return check;if(!s.pending)return NativeRoleRowCode::InvalidStage;
 struct Active{std::atomic<std::size_t>& c;explicit Active(std::atomic<std::size_t>& v):c(v){++c;}~Active(){--c;}} active(s.active);
 const auto result=State::Invoke(s.pending.get(),job,skill,amount);if(result!=NativeRoleRowCode::Ready)s.Quarantine();return result;
}
NativeRoleRowResult NativeRoleRows::Finish(){auto& s=*state_;const auto check=s.Check();if(check!=NativeRoleRowCode::Ready)return {check,{}};if(!s.pending)return {};auto result=NativeLevelSource::Rows(s.pending->output.address+0x568,std::move(s.pending->output.lease));s.pending.reset();s.hasPending=false;return {NativeRoleRowCode::Ready,std::move(result)};}
bool NativeRoleRows::Abort()noexcept{auto& s=*state_;if(s.Check()!=NativeRoleRowCode::Ready)return false;s.pending.reset();s.hasPending=false;return true;}
bool NativeRoleRows::Stop()noexcept{auto& s=*state_;if(std::this_thread::get_id()!=s.owner || s.disabled || s.active.load() || s.count.load())return false;s.pending.reset();s.hasPending=false;s.program={};s.closed=true;return true;}
NativeRoleRowInspection NativeRoleRows::Diagnostic()const noexcept{const auto& s=*state_;return {s.active.load(),s.count.load(),s.hasPending.load(),s.disabled.load(),s.closed.load()};}
}

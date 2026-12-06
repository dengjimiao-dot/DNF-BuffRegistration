#include "NativeControlSkill.h"
#include <atomic>
#include <malloc.h>
#include <new>
#include <thread>
namespace buffreg::client {
struct NativeControlSkillPool::State {
 struct Block {void* memory=nullptr;Block* next=nullptr;};
 const std::thread::id owner=std::this_thread::get_id();
 const std::shared_ptr<ControlSkillNativeOps> ops;
 std::atomic<Block*> retiredHead{nullptr};Block* quarantineHead=nullptr;
 std::atomic<unsigned> live{0},retired{0},quarantined{0};
 std::atomic<bool> closed{false},disabled{false};
 explicit State(std::shared_ptr<ControlSkillNativeOps> value):ops(std::move(value)){if(!ops)disabled=true;}
 bool OnOwner()const noexcept{return std::this_thread::get_id()==owner;}
 void Retire(Block* block)noexcept {
  ++retired;auto head=retiredHead.load(std::memory_order_acquire);
  do{block->next=head;}while(!retiredHead.compare_exchange_weak(head,block,std::memory_order_release,std::memory_order_acquire));
  --live;
 }
 void Quarantine(Block* block)noexcept {disabled=true;block->next=quarantineHead;quarantineHead=block;++quarantined;}
 ControlSkillCall Construct(Block* block)noexcept {try{return ops->Construct(reinterpret_cast<std::uintptr_t>(block->memory));}catch(...){return ControlSkillCall::Failure;}}
 ControlSkillCall Copy(Block* block,std::uintptr_t source)noexcept {try{return ops->Copy(reinterpret_cast<std::uintptr_t>(block->memory),source);}catch(...){return ControlSkillCall::Failure;}}
 bool Collect()noexcept {
  if(!OnOwner())return false;
  auto list=retiredHead.exchange(nullptr,std::memory_order_acq_rel);
  while(list){
   auto block=list;list=list->next;--retired;
   if(disabled){Quarantine(block);continue;}
   ControlSkillCall result=ControlSkillCall::Failure;
   try{result=ops->Destroy(reinterpret_cast<std::uintptr_t>(block->memory));}catch(...){}
   if(result!=ControlSkillCall::Ok){Quarantine(block);continue;}
   _aligned_free(block->memory);delete block;
  }
  return !disabled;
 }
 // No automatic native destruction on an arbitrary last-release thread.
 // Incomplete construction/copy/unwind is retained and disables new controls.
};
NativeControlSkillPool::NativeControlSkillPool(std::shared_ptr<ControlSkillNativeOps> ops):state_(std::make_shared<State>(std::move(ops))){}
NativeControlSkillPool::~NativeControlSkillPool(){if(!Stop()){state_->closed=true;state_->disabled=true;}}
ControlSkillCapture NativeControlSkillPool::Capture(std::uintptr_t source){
 auto& state=*state_;
 if(!state.OnOwner())return {ControlSkillCode::WrongThread,{}};
 if(state.closed)return {ControlSkillCode::Closed,{}};
 if(state.disabled)return {ControlSkillCode::Disabled,{}};
 if(!source)return {ControlSkillCode::InvalidSource,{}};
 if(!state.Collect())return {ControlSkillCode::Disabled,{}};
 auto memory=_aligned_malloc(0xb94,16);if(!memory)return {ControlSkillCode::OutOfMemory,{}};
 auto block=new(std::nothrow) State::Block{memory};if(!block){_aligned_free(memory);return {ControlSkillCode::OutOfMemory,{}};}
 if(state.Construct(block)!=ControlSkillCall::Ok || state.Copy(block,source)!=ControlSkillCall::Ok){state.Quarantine(block);return {ControlSkillCode::NativeFailure,{}};}
 ++state.live;
 try{
  auto owner=state_;std::shared_ptr<const void> lease(memory,[owner,block](const void*)noexcept{owner->Retire(block);});
  return {ControlSkillCode::Ready,{reinterpret_cast<std::uintptr_t>(memory),std::move(lease)}};
 }catch(const std::bad_alloc&){state.Collect();return {ControlSkillCode::OutOfMemory,{}};}
}
bool NativeControlSkillPool::Collect()noexcept{return state_->Collect();}
bool NativeControlSkillPool::Stop()noexcept{auto& state=*state_;if(!state.OnOwner() || state.live.load())return false;if(!state.Collect())return false;state.closed=true;return true;}
void NativeControlSkillPool::Abandon()noexcept{state_->closed=true;state_->disabled=true;}
ControlSkillDiagnostic NativeControlSkillPool::Diagnostic()const noexcept{auto& s=*state_;return {s.live.load(),s.retired.load(),s.quarantined.load(),s.closed.load(),s.disabled.load()};}
}

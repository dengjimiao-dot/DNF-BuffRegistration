#include "NativeCalculationItem.h"
#include <new>
namespace buffreg::client::inventory {
namespace {
struct Block {std::uintptr_t item=0;bool ownerBound=false;};
static_assert(sizeof(Block)<=NativeAttributeBytes,"Reuse existing native retirement storage");
class Storage final:public NativeAttributeOps {
 std::shared_ptr<NativeCalculationItemCalls> calls_;
public:
 explicit Storage(std::shared_ptr<NativeCalculationItemCalls> calls):calls_(std::move(calls)){}
 AttributeCall Construct(std::uintptr_t to)override{new(reinterpret_cast<void*>(to)) Block;return AttributeCall::Ok;}
 AttributeCall Copy(std::uintptr_t to,std::uintptr_t from)override{
  auto& block=*reinterpret_cast<Block*>(to);const auto& in=*reinterpret_cast<const NativeCalculationItemInput*>(from);
  const auto made=calls_->Create(in.selected.templateId,in.instance.address,in.source.infoFlag5c,0,block.item);
  if(made!=AttributeCall::Ok)return made;
  if(!block.item || block.item>0xfffff02bu)return AttributeCall::UnsupportedSource;
  if(!calls_->Supported(block.item,in.selected))return AttributeCall::UnsupportedSource;
  const auto extra=calls_->Supplement(block.item,in.source.supplement);if(extra!=AttributeCall::Ok)return extra;
  if(in.source.emblemsCaptured){const auto badges=calls_->Emblems(block.item,in.source.emblemIds);if(badges!=AttributeCall::Ok)return badges;}
  // Only this newly allocated object is bound; the real bag item is untouched.
  block.ownerBound=true;return calls_->SetOwner(block.item,in.actor);
 }
 AttributeCall Destroy(std::uintptr_t to)override{
  auto& block=*reinterpret_cast<Block*>(to);if(!block.item)return AttributeCall::Ok;
  // Detach the calculation object before its native deleting destructor. A
  // released character pointer is never followed by deferred native cleanup.
  if(block.ownerBound){const auto detached=calls_->SetOwner(block.item,0);if(detached!=AttributeCall::Ok)return detached;block.ownerBound=false;}
  const auto result=calls_->Destroy(block.item);if(result==AttributeCall::Ok)block.item=0;return result;
 }
};
std::shared_ptr<NativeAttributeOps> Wrap(std::shared_ptr<NativeCalculationItemCalls> calls){return calls?std::make_shared<Storage>(std::move(calls)):nullptr;}
struct Lifetime {std::shared_ptr<const void> storage,actor;};
}
NativeCalculationItemPool::NativeCalculationItemPool(std::shared_ptr<NativeCalculationItemCalls> calls):storage_(Wrap(std::move(calls))){}
NativeCalculationItemCapture NativeCalculationItemPool::Capture(const NativeCalculationItemInput& in){
 if(!in.source.constructionFieldsCaptured || in.source.item<0x10000 || in.source.item>0xfffff02bu || in.source.record!=in.source.item+0xfd0 || !in.instance || !in.selected.templateId || !in.selected.readSucceeded || !in.selected.eligible || in.actor<0x10000 || (!in.actorLease && !in.nativeCallBorrowed))return {AttributeCaptureCode::InvalidSource,{}};
 const auto slot=EquippedPosition(in.selected.slot);if(slot<0 || slot>=32)return {AttributeCaptureCode::InvalidSource,{}};
 auto captured=storage_.Capture(reinterpret_cast<std::uintptr_t>(&in));if(!captured.snapshot)return {captured.code,{}};
 const auto item=reinterpret_cast<const Block*>(captured.snapshot.address)->item;
 try{auto hold=std::make_shared<const Lifetime>(Lifetime{std::move(captured.snapshot.lease),in.actorLease});return {AttributeCaptureCode::Ready,{item,std::move(hold),in.source,in.instance,in.actor}};}
 catch(const std::bad_alloc&){captured.snapshot={};storage_.Collect();return {AttributeCaptureCode::OutOfMemory,{}};}
}
bool NativeCalculationItemPool::Collect()noexcept{return storage_.Collect();}
bool NativeCalculationItemPool::Stop()noexcept{return storage_.Stop();}
AttributeSnapshotDiagnostic NativeCalculationItemPool::Diagnostic()const noexcept{return storage_.Diagnostic();}
}

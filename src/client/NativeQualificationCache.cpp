#include "NativeQualificationCache.h"
namespace buffreg::client {
namespace {
class StorageOps final:public inventory::NativeAttributeOps {
 std::shared_ptr<NativeQualificationCacheOps> ops_;
public:
 explicit StorageOps(std::shared_ptr<NativeQualificationCacheOps> ops):ops_(std::move(ops)){}
 inventory::AttributeCall Construct(std::uintptr_t p)override{return ops_->Construct(p);}
 inventory::AttributeCall Copy(std::uintptr_t,std::uintptr_t)override{return inventory::AttributeCall::UnsupportedSource;}
 inventory::AttributeCall Destroy(std::uintptr_t p)override{return ops_->Destroy(p);}
};
std::shared_ptr<inventory::NativeAttributeOps> Storage(std::shared_ptr<NativeQualificationCacheOps> ops){return ops?std::make_shared<StorageOps>(std::move(ops)):nullptr;}
}
NativeQualificationCachePool::NativeQualificationCachePool(std::shared_ptr<NativeQualificationCacheOps> ops):storage_(Storage(std::move(ops))){}
NativeQualificationCacheCapture NativeQualificationCachePool::Create(){auto result=storage_.CreateDefault();return {result.code,{result.snapshot.address,std::move(result.snapshot.lease)}};}
bool NativeQualificationCachePool::Collect()noexcept{return storage_.Collect();}
bool NativeQualificationCachePool::Stop()noexcept{return storage_.Stop();}
inventory::AttributeSnapshotDiagnostic NativeQualificationCachePool::Diagnostic()const noexcept{return storage_.Diagnostic();}
}

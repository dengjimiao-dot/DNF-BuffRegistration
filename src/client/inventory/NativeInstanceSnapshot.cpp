#include "NativeInstanceSnapshot.h"
namespace buffreg::client::inventory {
namespace {
class StorageOps final:public NativeAttributeOps {
 std::shared_ptr<NativeInstanceOps> ops_;
public:
 explicit StorageOps(std::shared_ptr<NativeInstanceOps> ops):ops_(std::move(ops)){}
 AttributeCall Construct(std::uintptr_t target)override{return ops_->Construct(target);}
 AttributeCall Copy(std::uintptr_t target,std::uintptr_t source)override{return ops_->Copy(target,source);}
 AttributeCall Destroy(std::uintptr_t target)override{return ops_->Destroy(target);}
};
std::shared_ptr<NativeAttributeOps> Storage(std::shared_ptr<NativeInstanceOps> ops){return ops?std::make_shared<StorageOps>(std::move(ops)):nullptr;}
}
NativeInstanceSnapshotter::NativeInstanceSnapshotter(std::shared_ptr<NativeInstanceOps> ops):storage_(Storage(std::move(ops))){}
InstanceCapture NativeInstanceSnapshotter::Capture(std::uintptr_t source){auto result=storage_.Capture(source);return {result.code,{result.snapshot.address,std::move(result.snapshot.lease)}};}
bool NativeInstanceSnapshotter::Collect()noexcept{return storage_.Collect();}
bool NativeInstanceSnapshotter::Stop()noexcept{return storage_.Stop();}
AttributeSnapshotDiagnostic NativeInstanceSnapshotter::Diagnostic()const noexcept{return storage_.Diagnostic();}
}

#pragma once
#include "inventory/NativeAttributeSnapshot.h"
namespace buffreg::client {
constexpr std::size_t NativeQualificationCacheBytes=0x38;
struct NativeQualificationCache {std::uintptr_t address=0;std::shared_ptr<const void> lease;explicit operator bool()const noexcept{return address && static_cast<bool>(lease);}};
class NativeQualificationCacheOps {
public:virtual ~NativeQualificationCacheOps()=default;
 virtual inventory::AttributeCall Construct(std::uintptr_t)=0;
 virtual inventory::AttributeCall Destroy(std::uintptr_t)=0;
};
struct NativeQualificationCacheCapture {inventory::AttributeCaptureCode code=inventory::AttributeCaptureCode::Disabled;NativeQualificationCache cache;};
// Fresh native cache only: never copy an actor's existing qualification results.
class NativeQualificationCachePool {
public:
 explicit NativeQualificationCachePool(std::shared_ptr<NativeQualificationCacheOps>);
 NativeQualificationCacheCapture Create();bool Collect()noexcept;bool Stop()noexcept;
 inventory::AttributeSnapshotDiagnostic Diagnostic()const noexcept;
private:inventory::NativeAttributeSnapshotter storage_;
};
std::shared_ptr<NativeQualificationCacheOps> OpenNativeQualificationCacheOps();
}

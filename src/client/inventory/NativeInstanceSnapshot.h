#pragma once
#include "NativeAttributeSnapshot.h"
namespace buffreg::client::inventory {
constexpr std::size_t NativeInstanceBytes=0xbc;
// A distinct type: an instance record is never a full native attribute block.
struct NativeInstanceSnapshot {
 std::uintptr_t address=0;std::shared_ptr<const void> lease;
 explicit operator bool()const noexcept{return address && static_cast<bool>(lease);}
};
class NativeInstanceOps {
public:
 virtual ~NativeInstanceOps()=default;
 virtual AttributeCall Construct(std::uintptr_t)=0;
 virtual AttributeCall Copy(std::uintptr_t target,std::uintptr_t source)=0;
 virtual AttributeCall Destroy(std::uintptr_t)=0;
};
struct InstanceCapture {AttributeCaptureCode code=AttributeCaptureCode::Disabled;NativeInstanceSnapshot snapshot;};
// Reuses the owner-thread retirement storage privately, without exposing an
// instance as an attribute or claiming ownership of the enclosing game item.
class NativeInstanceSnapshotter {
public:
 explicit NativeInstanceSnapshotter(std::shared_ptr<NativeInstanceOps>);
 InstanceCapture Capture(std::uintptr_t);
 bool Collect()noexcept;bool Stop()noexcept;
 AttributeSnapshotDiagnostic Diagnostic()const noexcept;
private:NativeAttributeSnapshotter storage_;
};
std::shared_ptr<NativeInstanceOps> OpenNativeInstanceOps();
}

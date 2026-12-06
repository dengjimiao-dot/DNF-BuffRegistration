#pragma once
#include "NativeInstanceSnapshot.h"
#include "NativeFeatureEquipmentRead.h"
#include "core/ClientEquipmentSelection.h"
#include <array>
namespace buffreg::client {class NativeParameterCalls;}
namespace buffreg::client::inventory {
struct NativeCalculationItemInput {
 ClientEquipmentCandidate selected;
 NativeInstanceSnapshot instance;
 NativeInstanceOrigin source;
 std::uintptr_t actor=0;std::shared_ptr<const void> actorLease;bool nativeCallBorrowed=false;
};
// Creates an independently allocated native calculation representation, never an
// inventory instance. This API cannot submit moves/equipment events/transactions.
class NativeCalculationItemCalls {
public:
 virtual ~NativeCalculationItemCalls()=default;
 virtual AttributeCall Create(unsigned id,std::uintptr_t record,unsigned flag,unsigned variant,std::uintptr_t& out)=0;
 virtual bool Supported(std::uintptr_t,const ClientEquipmentCandidate&)const noexcept=0;
 virtual AttributeCall Supplement(std::uintptr_t,const std::array<unsigned char,8>&)=0;
 virtual AttributeCall Emblems(std::uintptr_t,const std::array<unsigned,2>&){return AttributeCall::UnsupportedSource;}
 virtual AttributeCall SetOwner(std::uintptr_t,std::uintptr_t actor)=0;
 virtual AttributeCall Destroy(std::uintptr_t)=0;
};
struct NativeCalculationItem {
 std::uintptr_t address=0;std::shared_ptr<const void> lease;
 // Per-cast provenance only; these observations are not permanent item identity.
 NativeInstanceOrigin source;NativeInstanceSnapshot instance;std::uintptr_t actor=0;
 bool HasMetadata()const noexcept{return address || lease || source.item || source.record || instance.address || instance.lease || actor;}
 explicit operator bool()const noexcept{return address && static_cast<bool>(lease);}
};
struct NativeCalculationItemCapture {AttributeCaptureCode code=AttributeCaptureCode::Disabled;NativeCalculationItem item;};
class NativeCalculationItemPool {
public:
 explicit NativeCalculationItemPool(std::shared_ptr<NativeCalculationItemCalls>);
 NativeCalculationItemCapture Capture(const NativeCalculationItemInput&);
 bool Collect()noexcept;bool Stop()noexcept;AttributeSnapshotDiagnostic Diagnostic()const noexcept;
private:NativeAttributeSnapshotter storage_;
};
// Validates the known client profile without creating objects or installing hooks.
std::shared_ptr<NativeCalculationItemCalls> OpenNativeCalculationItemCalls(std::shared_ptr<const NativeParameterCalls>);
}

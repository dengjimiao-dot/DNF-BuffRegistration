#pragma once
#include "NativeSlotLevelImage.h"
#include "NativeEquipmentParameterConsumer.h"
#include "inventory/NativeSource3LevelCollector.h"
#include <functional>
namespace buffreg::client {
enum class NativeSlotReadCode {Ready,Unavailable,NativeFault};
struct NativeSlotRead {NativeSlotReadCode code=NativeSlotReadCode::Unavailable;std::uintptr_t address=0;};
class NativeSlotCalls {
public:
 virtual ~NativeSlotCalls()=default;
 virtual std::uintptr_t MainAt(std::uintptr_t actor,unsigned)=0;
 virtual std::uintptr_t FallbackAt(std::uintptr_t actor,unsigned)=0;
 virtual bool Condition(std::uintptr_t item)=0;
 virtual std::uintptr_t Base(std::uintptr_t item)=0;
 virtual std::uintptr_t WornSet(std::uintptr_t item)=0;
 virtual NativeSlotRead Extra(std::uintptr_t actor,std::uintptr_t item)=0;
};
std::shared_ptr<NativeSlotCalls> MakeWin32NativeSlotCalls();
struct NativeHeldSlotItem {std::uintptr_t item=0;std::shared_ptr<const void> lease;};
struct NativeSlotReplacement {bool replace=false;NativeHeldSlotItem held;inventory::NativeAttributeSnapshot base;};
struct NativeSlotInput {
 std::uintptr_t actor=0,sourceSkill=0;std::uint64_t revision=0;
 std::shared_ptr<const void> actorLease;std::array<NativeSlotReplacement,32> replacements{};
 std::vector<NativeHeldSlotItem> originals;EquipmentParameterBinding parameters;
 std::shared_ptr<NativeSlotCalls> calls;std::shared_ptr<inventory::NativeSource3LevelCollector> source3;
 std::function<bool()> current;bool nativeCallBorrowed=false;
};
struct NativeSlotProgram {
 std::uintptr_t entry=0;std::shared_ptr<const void> lease;
 explicit operator bool()const noexcept{return entry && lease;}
};
NativeSlotLevelBindings NativeSlotCallbackBindings()noexcept;
NativeSlotProgram BuildNativeSlotProgram(const std::vector<unsigned char>&,std::uintptr_t preferred=0);
enum class NativeSlotCaptureCode:unsigned {Ready=0,RetrySlot=1,Rejected=2,NativeFault=3,InvalidInput=4,WrongThread=5,Closed=6,Disabled=7,AllocationFailed=8,ProviderFailure=9};
struct NativeSlotCapture {NativeSlotCaptureCode code=NativeSlotCaptureCode::InvalidInput;unsigned failedSlot=32;std::string reason;std::vector<NativeLevelSource> sources;};
struct NativeSlotCollectorInspection {std::size_t quarantined=0,active=0;bool disabled=false,closed=false;};
// Returns only ordered slot sources; no role suffix or finalizer is fabricated.
class NativeSlotCollector {
public:
 NativeSlotCollector(NativeSlotProgram,inventory::NativeAttributeSnapshotter&);
 ~NativeSlotCollector();
 NativeSlotCollector(const NativeSlotCollector&)=delete;
 NativeSlotCollector& operator=(const NativeSlotCollector&)=delete;
 NativeSlotCapture Capture(const NativeSlotInput&);
 // Derive registered sources from the final parameter context, never a second caller list.
 NativeSlotCapture CapturePrepared(const NativeSlotInput&);
 bool Stop()noexcept;NativeSlotCollectorInspection Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}

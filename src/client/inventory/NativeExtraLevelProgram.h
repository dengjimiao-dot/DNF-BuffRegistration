#pragma once
#include "NativeAttributeSnapshot.h"
#include <vector>
namespace buffreg::client::inventory {
enum class ExtraProgramCode {Invalid,Ready,IncompatibleCode,AllocationFailed,ProtectionFailed};
enum class ExtraLevelCode:unsigned {Continue=0,Captured=1,InvalidInput=3,WrongThread=4,Closed=5,Disabled=6,AllocationFailed=7,CaptureFailed=8,ProducerCppFailure=9,NativeFault=10,InvalidSequence=11};
struct NativeExtraLevelProgram {
 ExtraProgramCode status=ExtraProgramCode::Invalid;std::uintptr_t entry=0,captureCallback=0,modeCallback=0;
 std::shared_ptr<const void> lease;std::size_t bytes=0;
 explicit operator bool()const noexcept{return status==ExtraProgramCode::Ready && entry && captureCallback && modeCallback && lease;}
};
// Builds private RX code only; invokes no game method and changes no game code.
NativeExtraLevelProgram BuildNativeExtraLevelProgram(const std::vector<unsigned char>&,std::uintptr_t preferred=0);
// Same full-attribute collector; ordinary enchant keeps the original lookup call.
NativeExtraLevelProgram BuildNativeEnchantLevelProgram(const std::vector<unsigned char>&,std::uintptr_t preferred=0);
struct ExtraLevelInput {
 std::uintptr_t item=0,actor=0;
 // Caller provides real native leases, or borrows item/actor during the
 // original synchronous game-thread callback. Returned values are owned copies.
 std::shared_ptr<const void> itemLease,actorLease;bool nativeCallBorrowed=false;
};
struct ExtraLevelCapture {ExtraLevelCode code=ExtraLevelCode::InvalidInput;std::vector<NativeAttributeSnapshot> attributes;};
struct ExtraLevelDiagnostic {std::size_t quarantined=0,active=0;bool disabled=false,closed=false;};
class NativeExtraLevelCollector {
public:
 NativeExtraLevelCollector(NativeExtraLevelProgram,NativeAttributeSnapshotter&);
 ~NativeExtraLevelCollector();
 NativeExtraLevelCollector(const NativeExtraLevelCollector&)=delete;
 NativeExtraLevelCollector& operator=(const NativeExtraLevelCollector&)=delete;
 ExtraLevelCapture Capture(const ExtraLevelInput&);
 bool Stop()noexcept;ExtraLevelDiagnostic Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}

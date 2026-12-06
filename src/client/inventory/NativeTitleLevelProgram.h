#pragma once
#include "NativeAttributeSnapshot.h"
#include <vector>
namespace buffreg::client::inventory {
enum class TitleProgramCode {Invalid,Ready,IncompatibleCode,AllocationFailed,ProtectionFailed};
enum class TitleLevelCode:unsigned {Continue=0,Captured=1,SkipRemainder=2,InvalidInput=3,WrongThread=4,Closed=5,Disabled=6,AllocationFailed=7,CaptureFailed=8,ProducerCppFailure=9,NativeFault=10};
struct NativeTitleLevelProgram {
    TitleProgramCode status=TitleProgramCode::Invalid;
    std::uintptr_t entry=0,captureCallback=0;
    std::shared_ptr<const void> lease;std::size_t bytes=0;
    explicit operator bool()const noexcept{return status==TitleProgramCode::Ready && entry && captureCallback && lease;}
};
// Builds only private RX code. No game object lookup or native method executes.
NativeTitleLevelProgram BuildNativeTitleLevelProgram(const std::vector<unsigned char>& original,std::uintptr_t preferred=0);
struct TitleLevelInput {
    std::uintptr_t item=0,actor=0;
    // Real native retention or an explicit synchronous native-call borrow.
    std::shared_ptr<const void> itemLease,actorLease;bool nativeCallBorrowed=false;
};
struct TitleLevelCapture {TitleLevelCode code=TitleLevelCode::InvalidInput;NativeAttributeSnapshot rows;};
struct TitleLevelDiagnostic {std::size_t quarantined=0,active=0;bool disabled=false,closed=false;};
// Must be created, invoked and stopped on the native owner thread. Snapshotter
// outlives this collector and every returned row lease. Capture is synchronous.
class NativeTitleLevelCollector {
public:
    NativeTitleLevelCollector(NativeTitleLevelProgram,NativeAttributeSnapshotter&);
    ~NativeTitleLevelCollector();
    NativeTitleLevelCollector(const NativeTitleLevelCollector&)=delete;
    NativeTitleLevelCollector& operator=(const NativeTitleLevelCollector&)=delete;
    TitleLevelCapture Capture(const TitleLevelInput&);
    bool Stop()noexcept;
    TitleLevelDiagnostic Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}

#pragma once
#include "NativeLevelModeProgram.h"
#include "inventory/NativeReadValidation.h"
#include <optional>
namespace buffreg::client {
enum class NativeModeReadCode {Ready,WrongThread,StaleContext,UncachedComponent,UnownedComponent,InvalidSource,NativeFailure,SourceChanged,OutOfMemory};
struct NativeModeReadPin {std::uintptr_t component=0;std::shared_ptr<const void> guard;};
// Must hold both component lifetime and its readable list stable until released.
// Do not manufacture a pin from the manager pointer or a no-op deleter.
using NativeModeRetain=std::function<NativeModeReadPin(std::uintptr_t)>;
struct NativeModeCapture {
 NativeModeReadCode code=NativeModeReadCode::NativeFailure;
 std::optional<NativeLevelModeSnapshot> snapshot;
 explicit operator bool()const noexcept{return code==NativeModeReadCode::Ready && snapshot.has_value();}
};
class NativeLevelModeReader {
public:
 struct Impl;explicit NativeLevelModeReader(std::unique_ptr<Impl>);~NativeLevelModeReader();
 NativeModeCapture Capture(std::uint64_t roleEpoch,std::uint64_t readEpoch);
 // Cached native component borrowed only during this game-thread callback;
 // the returned skill list is copied and has no native lifetime dependency.
 NativeModeCapture CaptureNativeCall(std::uint64_t roleEpoch,std::uint64_t readEpoch);
private:
 NativeModeCapture CaptureImpl(std::uint64_t,std::uint64_t,bool);
 std::unique_ptr<Impl> impl_;
};
std::unique_ptr<NativeLevelModeReader> OpenNativeLevelModeReader(inventory::NativeReadValidation,NativeModeRetain={});
}

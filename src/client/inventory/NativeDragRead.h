#pragma once
#include "NativeReadValidation.h"
#include <cstdint>
#include <memory>
namespace buffreg::client::inventory {
enum class NativeDragReadCode {Observed,UnsupportedBuild,Disabled,WrongThread,StaleContext,
 NotDragging,UnsupportedSource,InvalidPayload,NoItem,UnsupportedObject,TemplateMismatch,NativeFailure,ChangedDuringRead,SourceMismatch};
struct NativeDragObservation {
 std::uint32_t payloadTag=0,nativeList=0,position=0,templateId=0;
 std::uint64_t roleEpoch=0,readEpoch=0;
};
// Value observation only. Never consumes a native drag, sends an item operation,
// changes any item or retains native objects. No pointer escapes.
class NativeDragReader {
public:
 struct Impl;explicit NativeDragReader(std::unique_ptr<Impl>);~NativeDragReader();
 NativeDragReadCode Read(std::uint64_t expectedRoleEpoch,std::uint64_t readEpoch,NativeDragObservation&);
 void Disable()noexcept;
private:std::unique_ptr<Impl> impl_;
};
// Explicit normal UI host use only; construction does not read an inventory or install hooks.
std::unique_ptr<NativeDragReader> OpenNativeDragReader(NativeReadValidation);
}

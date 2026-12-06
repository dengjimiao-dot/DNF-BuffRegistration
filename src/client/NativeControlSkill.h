#pragma once
#include "NativePreparation.h"
namespace buffreg::client {
enum class ControlSkillCall {Ok,Failure,NativeFault};
class ControlSkillNativeOps {
public:
 virtual ~ControlSkillNativeOps()=default;
 virtual ControlSkillCall Construct(std::uintptr_t)=0;
 virtual ControlSkillCall Copy(std::uintptr_t,std::uintptr_t)=0;
 virtual ControlSkillCall Destroy(std::uintptr_t)=0;
};
enum class ControlSkillCode {Ready,InvalidSource,WrongThread,Closed,Disabled,OutOfMemory,NativeFailure};
struct ControlSkillCapture {ControlSkillCode code=ControlSkillCode::Disabled;SkillAllocation skill;};
struct ControlSkillDiagnostic {unsigned live=0,retired=0,quarantined=0;bool closed=false,disabled=false;};
// ONLY baseline control objects: never expose to parameter getters/shared roots.
// Owner retains this pool through successful Stop; lease release only queues.
class NativeControlSkillPool {
 struct State;std::shared_ptr<State> state_;
public:
 explicit NativeControlSkillPool(std::shared_ptr<ControlSkillNativeOps>);
 ~NativeControlSkillPool();
 NativeControlSkillPool(const NativeControlSkillPool&)=delete;
 NativeControlSkillPool& operator=(const NativeControlSkillPool&)=delete;
 ControlSkillCapture Capture(std::uintptr_t source);
 bool Collect()noexcept;
 bool Stop()noexcept;
 void Abandon()noexcept;
 ControlSkillDiagnostic Diagnostic()const noexcept;
};
std::shared_ptr<ControlSkillNativeOps> OpenNativeControlSkillOps();
}

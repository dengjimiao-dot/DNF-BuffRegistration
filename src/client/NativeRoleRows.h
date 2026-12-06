#pragma once
#include "NativePreparation.h"
#include <memory>
namespace buffreg::client {
struct NativeRoleRowProgram {std::uintptr_t entry=0;std::shared_ptr<const void> lease;explicit operator bool()const noexcept{return entry && lease;}};
NativeRoleRowProgram BuildNativeRoleRowProgram(const std::vector<unsigned char>&,std::uintptr_t preferred=0);
enum class NativeRoleRowCode {Ready,InvalidStage,WrongThread,Closed,Disabled,AllocationFailed,CaptureFailed,CppFailure,NativeFault};
struct NativeRoleRowResult {NativeRoleRowCode code=NativeRoleRowCode::InvalidStage;NativeLevelSource rows;};
struct NativeRoleRowInspection {std::size_t active=0,quarantined=0;bool pending=false,disabled=false,closed=false;};
// Consumes native producer arguments, not PVF controls. Begin owns an empty native
// attribute, Append runs the original protected row writer, Finish publishes568
// as Rows only after successful producer completion. Snapshotter must outlive it.
class NativeRoleRows {
public:
 NativeRoleRows(NativeRoleRowProgram,inventory::NativeAttributeSnapshotter&);~NativeRoleRows();
 NativeRoleRows(const NativeRoleRows&)=delete;NativeRoleRows& operator=(const NativeRoleRows&)=delete;
 NativeRoleRowCode Begin();NativeRoleRowCode Append(unsigned job,unsigned skill,int amount);
 NativeRoleRowResult Finish();bool Abort()noexcept;bool Stop()noexcept;NativeRoleRowInspection Diagnostic()const noexcept;
private:struct State;std::unique_ptr<State> state_;
};
}

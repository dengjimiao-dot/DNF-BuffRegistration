#pragma once
#include "ui/RegistrationPanel.h"
namespace buffreg::client::ui {
enum class WindowStatus {Dormant,Ready,UnsupportedClient,HostUnavailable,LayoutMissing,
 ResourceFailure,WindowIdUnavailable,FactoryRejected,WrongThread,NativeFailure,
 ControlUnavailable,DisabledRestartRequired};
struct WindowDiagnostic {WindowStatus status=WindowStatus::Dormant;int stage=0,controlId=0,windowId=-1;};
struct WindowCallbacks {
 void* context=nullptr;
 // displayedSession belongs to the last fully painted local editor frame.
 // Must enqueue only; do not call Save, other blocking storage methods here.
 void (*postControlEvent)(void*,int controlId,int eventType,std::uint64_t displayedSession)=nullptr;
 // Must copy a previously published frame without waiting for storage locks.
 bool (*copyFrame)(void*,PanelFrame*)=nullptr;
 // Native release callback only: read the still-live drag now and enqueue values.
 // Never postpone its source read until Tick, or perform an item transaction.
 // False means unavailable/rejected; owned releases are still consumed safely.
 bool (*postNativeDrop)(void*,int controlId,std::uint64_t displayedSession)=nullptr;
};
// Explicit future normal-host entry only. Nothing runs at module load.
// Owner must keep callback context alive until DisableRegistrationWindow returns.
// Successful activation pins this already-loaded module and keeps the ID/resource
// until process exit: native manager caches cannot yet be safely hot-unregistered.
WindowStatus StartRegistrationWindow(WindowCallbacks callbacks,const wchar_t* diskLayout);
bool RegistrationWindowOpen() noexcept;
void ToggleRegistrationWindow() noexcept;
void TickRegistrationWindow() noexcept;
void DisableRegistrationWindow() noexcept;
WindowDiagnostic RegistrationWindowDiagnostic() noexcept;
}
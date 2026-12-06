#pragma once
#include "LocalRegistrationController.h"
#include "../inventory/NativeDragRead.h"
#include "../inventory/NativeFeatureEquipmentRead.h"
namespace buffreg::client::ui {
struct UiReadContext {std::uintptr_t actor=0;std::uint64_t roleEpoch=0,readEpoch=0;};
class NativeRegistrationBridge {
 LocalRegistrationController& editor_;inventory::NativeDragReader& drag_;inventory::NativeFeatureEquipmentReader& equipment_;
 std::function<bool(UiReadContext&)> readContext_;
 static void Control(void*,int,int,std::uint64_t);
 static bool Frame(void*,PanelFrame*);
 static bool Drop(void*,int,std::uint64_t);
public:
 NativeRegistrationBridge(LocalRegistrationController&,inventory::NativeDragReader&,inventory::NativeFeatureEquipmentReader&,std::function<bool(UiReadContext&)>);
 WindowCallbacks Callbacks()noexcept;
 bool SubmitDrop(int control,std::uint64_t displayedSession)noexcept;
};
}

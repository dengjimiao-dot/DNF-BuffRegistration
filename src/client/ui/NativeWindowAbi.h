#pragma once
namespace buffreg::client::ui {
using WindowBuilder=void*(__cdecl*)(void* manager,int windowId);
void* GuardedWindowBuild(WindowBuilder builder,void* manager,int windowId,bool& fault) noexcept;
}
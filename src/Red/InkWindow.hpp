#pragma once

namespace Red
{
struct inkVirtualCursor
{
    uint8_t unk00[0x10]; // 00
    bool isVisible;      // 10
};
RED4EXT_ASSERT_OFFSET(inkVirtualCursor, isVisible, 0x10);
}

namespace Raw::inkWindow
{
using CursorLock = Core::OffsetPtr<0x280, Red::SharedSpinLock>;
using Cursor = Core::OffsetPtr<0x288, Red::inkVirtualCursor>;

constexpr auto Construct = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWindow_ctor,
    /* type = */ void (*)(Red::inkWindow* aWindow)>();

constexpr auto Destruct = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWindow_dtor,
    /* type = */ void (*)(Red::inkWindow* aWindow)>();

constexpr auto TogglePointerInput = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWindow_TogglePointerInput,
    /* type = */ void (*)(Red::inkWindow* aWindow, bool aEnabled)>();

constexpr auto SetPointerWidget = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWindow_SetPointerWidget,
    /* type = */ void (*)(Red::inkWindow* aWindow, const Red::Handle<Red::inkWidget>& aCursor)>();
}

namespace Raw::inkVirtualCursor
{
constexpr auto SetCursorVisibility = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkVirtualCursor_SetCursorVisibility,
    /* type = */ void (*)(Red::inkVirtualCursor* aCursor, bool aVisible)>();
}

namespace Red
{
inline void SetCursorVisibility(inkWindow* aWindow, bool aVisible)
{
    std::shared_lock _(Raw::inkWindow::CursorLock::Ref(aWindow));
    Raw::inkVirtualCursor::SetCursorVisibility(Raw::inkWindow::Cursor::Ptr(aWindow), aVisible);
}

inline bool IsCursorVisible(inkWindow* aWindow)
{
    std::shared_lock _(Raw::inkWindow::CursorLock::Ref(aWindow));
    return Raw::inkWindow::Cursor::Ref(aWindow).isVisible;
}
}

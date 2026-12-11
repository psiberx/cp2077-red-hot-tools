#pragma once

namespace Red
{
struct inkPointerHandler
{
    struct WidgetData
    {
        WeakHandle<inkWidget> widget;
        inkDrawArea area;
        RectF clip;
        DynArray<int32_t> children;
        int32_t parent;
        WeakPtr<inkPointerHandler> handler;
    };
    RED4EXT_ASSERT_SIZE(WidgetData, 0x98);

    using AllocatorType = Memory::Ink_HitTestAllocator;

    virtual ~inkPointerHandler() = 0; // 00
    virtual void CollectWidgets(DynArray<Handle<inkWidget>>& aOut, Vector2& aPointerScreenPosition,
                                Vector2& aPointerWindowPosition, Vector2& aPointerSize) = 0; // 08
    virtual WeakHandle<inkVirtualWindow> GetActiveWindow() = 0;                              // 10

    void Reset(int32_t* aArea);
    void Override(const SharedPtr<inkPointerHandler>& aHandler, int32_t aIndex); // ink::HittestGrid::InsertCustomHitTester

    static SharedPtr<inkPointerHandler> Create();

    int32_t unk08;                // 08
    int32_t unk0C;                // 0C
    DynArray<WidgetData> widgets; // 10
};
RED4EXT_ASSERT_OFFSET(inkPointerHandler, widgets, 0x10);
}

namespace Raw::inkPointerHandler
{
constexpr auto Create = Core::RawFunc<
    /* addr = */ Red::AddressLib::inkPointerHandler_Create,
    /* type = */ void (*)(Red::SharedPtr<Red::inkPointerHandler>& aOut)>();

constexpr auto Reset = Core::RawFunc<
    /* addr = */ Red::AddressLib::inkPointerHandler_Reset,
    /* type = */ void (*)(Red::inkPointerHandler* aHandler, int32_t* aArea)>();
}

namespace Red
{
inline SharedPtr<inkPointerHandler> inkPointerHandler::Create()
{
    SharedPtr<inkPointerHandler> handler;
    Raw::inkPointerHandler::Create(handler);
    return handler;
}

inline void inkPointerHandler::Reset(int32_t* aArea)
{
    Raw::inkPointerHandler::Reset(this, aArea);
}

inline void inkPointerHandler::Override(const SharedPtr<inkPointerHandler>& aHandler, int32_t aIndex)
{
    if (aIndex >= 0 && aIndex < widgets.Size())
    {
        widgets[aIndex].handler = aHandler;
    }
}
}

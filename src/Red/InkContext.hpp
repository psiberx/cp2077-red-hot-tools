#pragma once

#include "Red/InkInput.hpp"

namespace Red
{
struct inkDrawContext
{
    static const inkDrawContext* Resolve(const Handle<inkWidget>& aWidget);

    WeakHandle<inkWidget> widget; // 00
    inkDrawArea drawArea;         // 10
};
RED4EXT_ASSERT_SIZE(inkDrawContext, 0x60);
RED4EXT_ASSERT_OFFSET(inkDrawContext, drawArea, 0x10);

struct inkWidgetContext
{
    inkWidgetContext() = default;
    inkWidgetContext(inkWidgetContext& aOther);
    inkWidgetContext(inkWidgetContext& aOther, inkPointerHandler* aPointerHandler);

    void AddInteractiveWidget(const Red::WeakHandle<Red::inkWidget>& aWidget,
                              bool aVisible = true, bool aAffectsLayout = false);

    uint64_t unk00;                    // 00
    inkPointerHandler* pointerHandler; // 08
    uint8_t unk10[0x74 - 0x10];        // 10
    int32_t hitTesterIndex;            // 74
    uint8_t unk78[0x88 - 0x78];        // 78
};
RED4EXT_ASSERT_SIZE(inkWidgetContext, 0x88);
RED4EXT_ASSERT_OFFSET(inkWidgetContext, pointerHandler, 0x08);
}

namespace Raw::inkDrawArea
{
constexpr auto GetBoundingRect = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkDrawArea_GetBoundingRect,
    /* type = */ void (*)(const Red::inkDrawArea& aArea, Red::inkRectangle& aOut, bool aGlobal)>();
}

namespace Raw::inkWidgetContext
{
constexpr auto Clone = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWidgetContext_Clone,
    /* type = */ void (*)(Red::inkWidgetContext& aContext, const Red::inkWidgetContext& aFrom)>();

constexpr auto AddWidget = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWidgetContext_AddWidget,
    /* type = */ void (*)(Red::inkWidgetContext& aContext, const Red::WeakHandle<Red::inkWidget>& aWidget,
                          bool aVisible, bool aAffectsLayoutWhenHidden)>();
}

namespace Red
{
inline inkWidgetContext::inkWidgetContext(inkWidgetContext& aOther)
{
    Raw::inkWidgetContext::Clone(*this, aOther);
}

inline inkWidgetContext::inkWidgetContext(inkWidgetContext& aOther, inkPointerHandler* aPointerHandler)
{
    Raw::inkWidgetContext::Clone(*this, aOther);
    pointerHandler = aPointerHandler;
}

inline void inkWidgetContext::AddInteractiveWidget(const WeakHandle<inkWidget>& aWidget,
                                                 bool aVisible, bool aAffectsLayout)
{
    Raw::inkWidgetContext::AddWidget(*this, aWidget, aVisible, aAffectsLayout);
}

inline const inkDrawContext* inkDrawContext::Resolve(const Handle<inkWidget>& aWidget)
{
    Handle<inkWidget> parentWidget;

    {
        std::shared_lock _(aWidget->parentLock);
        parentWidget = aWidget->parentWidget.Lock();
    }

    if (parentWidget)
    {
        const auto& drawContexts = *Raw::inkWidget::DrawContexts::Ref(parentWidget);
        for (const auto& drawContext : drawContexts)
        {
            if (drawContext.widget.instance == aWidget)
            {
                return &drawContext;
            }
        }
    }

    return nullptr;
}
}

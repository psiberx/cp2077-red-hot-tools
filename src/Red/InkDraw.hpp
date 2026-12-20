#pragma once

namespace Red
{
struct inkArrangedWidget
{
    WeakHandle<inkWidget> widget; // 00
    inkDrawArea area;             // 10
};
RED4EXT_ASSERT_SIZE(inkArrangedWidget, 0x60);

struct inkHittestGrid
{
    struct CachedWidget
    {
        WeakHandle<inkWidget> widget;            // 00
        inkDrawArea drawArea;                    // 10
        RectF clipRect;                          // 5C
        DynArray<int32_t> childrenIndexes;       // 70
        int32_t parentIndex;                     // 80
        WeakPtr<inkHittestGrid> customHitTester; // 88
    };
    RED4EXT_ASSERT_SIZE(CachedWidget, 0x98);
    RED4EXT_ASSERT_OFFSET(CachedWidget, drawArea, 0x10);
    RED4EXT_ASSERT_OFFSET(CachedWidget, clipRect, 0x5C);
    RED4EXT_ASSERT_OFFSET(CachedWidget, customHitTester, 0x88);

    struct Cell
    {
        DynArray<int32_t> widgets; // 00
    };
    RED4EXT_ASSERT_SIZE(Cell, 0x10);

    using AllocatorType = Memory::Ink_HitTestAllocator;

    virtual ~inkHittestGrid() = 0; // 00
    virtual void GetBubblePath(DynArray<Handle<inkWidget>>& aOut, Vector2& aPointerScreenPosition,
                               Vector2& aPointerWindowPosition, Vector2& aPointerSize) = 0; // 08
    virtual WeakHandle<inkVirtualWindow> GetActiveWindow() = 0;                             // 10

    void ClearGrid(const Point& aArea);
    void InsertCustomHitTester(const SharedPtr<inkHittestGrid>& aHitTester, int32_t aIndex);
    int32_t InsertWidget(int32_t aParentIndex, bool aVisible, bool aAffectsLayoutWhenHidden,
                         const inkArrangedWidget& aWidget, const RectF& aClipRect);

    static SharedPtr<inkHittestGrid> Create();

    Point size;                     // 08
    DynArray<CachedWidget> widgets; // 10
    DynArray<Cell> cells;           // 20
};
RED4EXT_ASSERT_OFFSET(inkHittestGrid, widgets, 0x10);

using inkHittestGridPtr = SharedPtr<inkHittestGrid>;

struct inkDrawArguments
{
    inkDrawArguments() = default;
    inkDrawArguments(const inkDrawArguments& aOther);
    inkDrawArguments(const inkDrawArguments& aOther, inkHittestGrid* aHitTester);

    uint64_t drawStack{};         // 00 - ink::DrawingStack*
    inkHittestGrid* hitTester{};  // 08
    inkDrawArea drawArea;         // 10
    RectF clipRect{};             // 5C
    uint8_t unk6C[0x74 - 0x6C]{}; // 6C
    int32_t hitTesterIndex{};     // 74
    uint8_t unk78[0x88 - 0x78]{}; // 78
};
RED4EXT_ASSERT_SIZE(inkDrawArguments, 0x88);
RED4EXT_ASSERT_OFFSET(inkDrawArguments, hitTester, 0x08);
RED4EXT_ASSERT_OFFSET(inkDrawArguments, drawArea, 0x10);
RED4EXT_ASSERT_OFFSET(inkDrawArguments, clipRect, 0x5C);
RED4EXT_ASSERT_OFFSET(inkDrawArguments, hitTesterIndex, 0x74);
}

namespace Raw::inkHittestGrid
{
constexpr auto Create = Core::RawFunc<
    /* addr = */ Red::AddressLib::inkHittestGrid_Create,
    /* type = */ void (*)(Red::inkHittestGridPtr& aOut)>();

constexpr auto Assign = Core::RawFunc<
    /* addr = */ Red::AddressLib::inkHittestGrid_Assign,
    /* type = */ void* (*)(Red::inkHittestGridPtr& aLhs, Red::inkHittestGridPtr& aRhs)>();

constexpr auto ClearGrid = Core::RawFunc<
    /* addr = */ Red::AddressLib::inkHittestGrid_ClearGrid,
    /* type = */ void (*)(Red::inkHittestGrid* aHitTester, const Red::Point& aArea)>();

constexpr auto InsertWidget = Core::RawFunc<
    /* addr = */ Red::AddressLib::inkHittestGrid_InsertWidget,
    /* type = */ int32_t (*)(Red::inkHittestGrid* aHitTester, int32_t aParentIndex, bool aVisible,
                             bool aAffectsLayoutWhenHidden, const Red::inkArrangedWidget& aWidget,
                             const Red::RectF& aClipRect)>();
}

namespace Raw::inkDrawArea
{
constexpr auto GetBoundingRect = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkDrawArea_GetBoundingRect,
    /* type = */ void (*)(const Red::inkDrawArea& aArea, Red::inkRectangle& aOut, bool aGlobal)>();
}

namespace Raw::inkLayer
{
constexpr auto GetHitTester = Core::RawVFunc<
    /* addr = */ 0x128,
    /* type = */ Red::inkHittestGrid* (Red::inkLayer::*)()>();
}

namespace Raw::inkWindow
{
using HitTester = Core::OffsetPtr<0x268, Red::inkHittestGridPtr>;
}

namespace Raw::inkWidget
{
using ArrangedChildren = Core::OffsetPtr<0x1D0, Red::DynArray<Red::inkArrangedWidget>*>;

constexpr auto Draw = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkWidget_Draw,
    /* type = */ void (*)(Red::inkWidget* aWidget, Red::inkDrawArguments& aDrawArgs)>();
}

namespace Raw::inkCacheWidget
{
using HitTester = Core::OffsetPtr<0x290, Red::inkHittestGridPtr>;

constexpr auto DrawTexture = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkCacheWidget_DrawTexture,
    /* type = */ void* (*)(Red::inkWidget * aWidget, Red::Handle<Red::DynamicTexture>& aOut,
                           Red::inkDrawArguments& aDrawArgs)>();

constexpr auto InitHitTester = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkCacheWidget_InitHitTester,
    /* type = */ void (*)(Red::inkWidget* aWidget, Red::inkDrawArguments& aDrawArgs)>();
}

namespace Raw::inkViewportWidget
{
using HitTester = Core::OffsetPtr<0x240, Red::inkHittestGridPtr>;

constexpr auto Draw = Core::RawFunc<
    /* addr = */ Red::AddressLib::InkViewportWidget_Draw,
    /* type = */ void (*)(Red::inkWidget* aWidget, Red::inkDrawArguments& aDrawArgs)>();
}

namespace Red
{
inline inkHittestGridPtr inkHittestGrid::Create()
{
    inkHittestGridPtr handler;
    Raw::inkHittestGrid::Create(handler);
    return handler;
}

inline void inkHittestGrid::ClearGrid(const Point& aArea)
{
    Raw::inkHittestGrid::ClearGrid(this, aArea);
}

inline void inkHittestGrid::InsertCustomHitTester(const inkHittestGridPtr& aHitTester, int32_t aIndex)
{
    if (aIndex >= 0 && aIndex < widgets.Size())
    {
        widgets[aIndex].customHitTester = aHitTester;
    }
}

inline void RecordHittestGeometry(inkDrawArguments& aArgs, const WeakHandle<inkWidget>& aWidget, bool aVisible,
                                  bool aAffectsLayoutWhenHidden)
{
    if (aArgs.hitTester)
    {
        inkArrangedWidget arrangedWidget;
        arrangedWidget.widget = aWidget;
        arrangedWidget.area = aArgs.drawArea;

        aArgs.hitTesterIndex = aArgs.hitTester->InsertWidget(aArgs.hitTesterIndex, aVisible, aAffectsLayoutWhenHidden,
                                                             arrangedWidget, aArgs.clipRect);
    }
}

inline int32_t inkHittestGrid::InsertWidget(int32_t aParentIndex, bool aVisible, bool aAffectsLayoutWhenHidden,
                                            const inkArrangedWidget& aWidget, const RectF& aClipRect)
{
    return Raw::inkHittestGrid::InsertWidget(this, aParentIndex, aVisible, aAffectsLayoutWhenHidden, aWidget,
                                             aClipRect);
}

inline inkDrawArguments::inkDrawArguments(const inkDrawArguments& aOther)
    : drawStack(aOther.drawStack)
    , hitTester(aOther.hitTester)
    , drawArea(aOther.drawArea)
    , clipRect(aOther.clipRect)
    , hitTesterIndex(aOther.hitTesterIndex)
{
    std::copy_n(aOther.unk6C, sizeof(unk6C), unk6C);
    std::copy_n(aOther.unk78, sizeof(unk78), unk78);
}

inline inkDrawArguments::inkDrawArguments(const inkDrawArguments& aOther, inkHittestGrid* aHitTester)
    : inkDrawArguments(aOther)
{
    hitTester = aHitTester;
}

inline bool IsEffectivelyVisibleWidget(inkWidget* aWidget)
{
    if (!aWidget->visible)
    {
        return false;
    }

    if ((aWidget->flags & 1) == 0)
    {
        return false;
    }

    return std::clamp(aWidget->opacity, 0.0f, 1.0f) > 0.00001f;
}

inline inkDrawArea GetWidgetDrawArea(const Handle<inkWidget>& aWidget)
{
    Handle<inkWidget> parentWidget;

    {
        std::shared_lock _(aWidget->parentLock);
        parentWidget = aWidget->parentWidget.Lock();
    }

    if (parentWidget)
    {
        const auto& arrangedChildren = *Raw::inkWidget::ArrangedChildren::Ref(parentWidget);
        for (const auto& arrangedWidget : arrangedChildren)
        {
            if (arrangedWidget.widget.instance == aWidget)
            {
                return arrangedWidget.area;
            }
        }
    }

    return {};
}
}

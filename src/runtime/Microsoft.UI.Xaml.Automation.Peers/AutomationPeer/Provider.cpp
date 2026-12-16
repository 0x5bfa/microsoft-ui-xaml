// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "PatternProviders.h"
#include "TextProviders.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/WebView2AutomationPeer/HwndInterop.h"
#include <array>
#include <cmath>
#include <commctrl.h>
#include <unordered_set>
#include "WinUI.automation.g.inl"

namespace mux::runtime
{
    struct PatternEntry
    {
        PATTERNID id;
        PROPERTYID available;
        ::IUnknown* (*resolve)(ProviderTarget const&, Peer const&);
        bool (*supported)(Peer const&);
    };

    template<class Adapter>
    constexpr PatternEntry pattern(PATTERNID id, PROPERTYID available)
    {
        return { id, available,
            [](ProviderTarget const& target, Peer const& peer) -> ::IUnknown*
            {
                return Adapter::resolve(target, peer).detach();
            },
            [](Peer const& peer)
            {
                Object value = peer.GetPattern(Adapter::kind);
                return value.try_as<typename Adapter::Provider>() || value.try_as<typename Adapter::Interface>();
            }
        };
    }

    // TextRange has no PATTERNID. Text providers return ITextRangeProvider
    // objects directly, including in SAFEARRAYs for selection and visibility.
    static constexpr PatternEntry pattern_entries[] = {
        pattern<InvokePattern>(UIA_InvokePatternId, UIA_IsInvokePatternAvailablePropertyId),
        pattern<SelectionPattern>(UIA_SelectionPatternId, UIA_IsSelectionPatternAvailablePropertyId),
        pattern<ValuePattern>(UIA_ValuePatternId, UIA_IsValuePatternAvailablePropertyId),
        pattern<RangeValuePattern>(UIA_RangeValuePatternId, UIA_IsRangeValuePatternAvailablePropertyId),
        pattern<ScrollPattern>(UIA_ScrollPatternId, UIA_IsScrollPatternAvailablePropertyId),
        pattern<ScrollItemPattern>(UIA_ScrollItemPatternId, UIA_IsScrollItemPatternAvailablePropertyId),
        pattern<ExpandCollapsePattern>(UIA_ExpandCollapsePatternId, UIA_IsExpandCollapsePatternAvailablePropertyId),
        pattern<GridPattern>(UIA_GridPatternId, UIA_IsGridPatternAvailablePropertyId),
        pattern<GridItemPattern>(UIA_GridItemPatternId, UIA_IsGridItemPatternAvailablePropertyId),
        pattern<MultipleViewPattern>(UIA_MultipleViewPatternId, UIA_IsMultipleViewPatternAvailablePropertyId),
        pattern<WindowPattern>(UIA_WindowPatternId, UIA_IsWindowPatternAvailablePropertyId),
        pattern<SelectionItemPattern>(UIA_SelectionItemPatternId, UIA_IsSelectionItemPatternAvailablePropertyId),
        pattern<DockPattern>(UIA_DockPatternId, UIA_IsDockPatternAvailablePropertyId),
        pattern<TablePattern>(UIA_TablePatternId, UIA_IsTablePatternAvailablePropertyId),
        pattern<TableItemPattern>(UIA_TableItemPatternId, UIA_IsTableItemPatternAvailablePropertyId),
        pattern<TogglePattern>(UIA_TogglePatternId, UIA_IsTogglePatternAvailablePropertyId),
        pattern<TransformPattern>(UIA_TransformPatternId, UIA_IsTransformPatternAvailablePropertyId),
        pattern<Transform2Pattern>(UIA_TransformPattern2Id, UIA_IsTransformPattern2AvailablePropertyId),
        pattern<ItemContainerPattern>(UIA_ItemContainerPatternId, UIA_IsItemContainerPatternAvailablePropertyId),
        pattern<VirtualizedItemPattern>(UIA_VirtualizedItemPatternId, UIA_IsVirtualizedItemPatternAvailablePropertyId),
        pattern<AnnotationPattern>(UIA_AnnotationPatternId, UIA_IsAnnotationPatternAvailablePropertyId),
        pattern<DragPattern>(UIA_DragPatternId, UIA_IsDragPatternAvailablePropertyId),
        pattern<DropTargetPattern>(UIA_DropTargetPatternId, UIA_IsDropTargetPatternAvailablePropertyId),
        pattern<ObjectModelPattern>(UIA_ObjectModelPatternId, UIA_IsObjectModelPatternAvailablePropertyId),
        pattern<SpreadsheetPattern>(UIA_SpreadsheetPatternId, UIA_IsSpreadsheetPatternAvailablePropertyId),
        pattern<SpreadsheetItemPattern>(UIA_SpreadsheetItemPatternId, UIA_IsSpreadsheetItemPatternAvailablePropertyId),
        pattern<StylesPattern>(UIA_StylesPatternId, UIA_IsStylesPatternAvailablePropertyId),
        pattern<SynchronizedInputPattern>(UIA_SynchronizedInputPatternId, UIA_IsSynchronizedInputPatternAvailablePropertyId),
        pattern<CustomNavigationPattern>(UIA_CustomNavigationPatternId, UIA_IsCustomNavigationPatternAvailablePropertyId),
        pattern<TextPattern>(UIA_TextPatternId, UIA_IsTextPatternAvailablePropertyId),
        pattern<Text2Pattern>(UIA_TextPattern2Id, UIA_IsTextPattern2AvailablePropertyId),
        pattern<TextEditPattern>(UIA_TextEditPatternId, UIA_IsTextEditPatternAvailablePropertyId),
        pattern<TextChildPattern>(UIA_TextChildPatternId, UIA_IsTextChildPatternAvailablePropertyId),
    };

    struct PatternProperty
    {
        PROPERTYID id;
        automation::AutomationProperty (*identifier)();
        void (*read)(ProviderTarget const&, Peer const&, Variant&);
    };

    // Use the native getter for both direct UIA calls and property requests.
    // Its BSTR, interface or SAFEARRAY ownership transfers to the VARIANT.
    template<class Native, class T>
    static void read_native(Native* provider, HRESULT (STDMETHODCALLTYPE Native::*getter)(T*),
        VARTYPE type, Variant& value)
    {
        T result{};
        check_hresult((provider->*getter)(&result));
        if constexpr (std::is_same_v<T, BSTR>)
        {
            value.bstrVal = result;
            value.vt = VT_BSTR;
        }
        else if constexpr (std::is_same_v<T, ::IRawElementProviderSimple*>) value.object(result);
        else if constexpr (std::is_same_v<T, SAFEARRAY*>) value.array(type, result);
        else if constexpr (std::is_same_v<T, double>) value.set(result);
        else if (type == VT_BOOL) value.set(result != FALSE);
        else value.set(int(result));
    }

    template<class Adapter, auto Getter, VARTYPE Type = VT_I4>
    static void read_pattern(ProviderTarget const& target, Peer const& peer, Variant& value)
    {
        if (auto provider = Adapter::resolve(target, peer, true))
            read_native(provider.get(), Getter, Type, value);
    }

    namespace ids = automation::implementation;
    static constexpr PatternProperty pattern_properties[] = {
        { UIA_SelectionSelectionPropertyId, &ids::SelectionPatternIdentifiers::SelectionProperty,
            &read_pattern<SelectionPattern, &::ISelectionProvider::GetSelection, VT_UNKNOWN> },
        { UIA_SelectionCanSelectMultiplePropertyId, &ids::SelectionPatternIdentifiers::CanSelectMultipleProperty,
            &read_pattern<SelectionPattern, &::ISelectionProvider::get_CanSelectMultiple, VT_BOOL> },
        { UIA_SelectionIsSelectionRequiredPropertyId, &ids::SelectionPatternIdentifiers::IsSelectionRequiredProperty,
            &read_pattern<SelectionPattern, &::ISelectionProvider::get_IsSelectionRequired, VT_BOOL> },
        { UIA_ValueValuePropertyId, &ids::ValuePatternIdentifiers::ValueProperty,
            &read_pattern<ValuePattern, &::IValueProvider::get_Value> },
        { UIA_ValueIsReadOnlyPropertyId, &ids::ValuePatternIdentifiers::IsReadOnlyProperty,
            &read_pattern<ValuePattern, &::IValueProvider::get_IsReadOnly, VT_BOOL> },
        { UIA_RangeValueValuePropertyId, &ids::RangeValuePatternIdentifiers::ValueProperty,
            &read_pattern<RangeValuePattern, &::IRangeValueProvider::get_Value> },
        { UIA_RangeValueIsReadOnlyPropertyId, &ids::RangeValuePatternIdentifiers::IsReadOnlyProperty,
            &read_pattern<RangeValuePattern, &::IRangeValueProvider::get_IsReadOnly, VT_BOOL> },
        { UIA_RangeValueMaximumPropertyId, &ids::RangeValuePatternIdentifiers::MaximumProperty,
            &read_pattern<RangeValuePattern, &::IRangeValueProvider::get_Maximum> },
        { UIA_RangeValueMinimumPropertyId, &ids::RangeValuePatternIdentifiers::MinimumProperty,
            &read_pattern<RangeValuePattern, &::IRangeValueProvider::get_Minimum> },
        { UIA_RangeValueLargeChangePropertyId, &ids::RangeValuePatternIdentifiers::LargeChangeProperty,
            &read_pattern<RangeValuePattern, &::IRangeValueProvider::get_LargeChange> },
        { UIA_RangeValueSmallChangePropertyId, &ids::RangeValuePatternIdentifiers::SmallChangeProperty,
            &read_pattern<RangeValuePattern, &::IRangeValueProvider::get_SmallChange> },
        { UIA_ScrollHorizontalScrollPercentPropertyId, &ids::ScrollPatternIdentifiers::HorizontalScrollPercentProperty,
            &read_pattern<ScrollPattern, &::IScrollProvider::get_HorizontalScrollPercent> },
        { UIA_ScrollVerticalScrollPercentPropertyId, &ids::ScrollPatternIdentifiers::VerticalScrollPercentProperty,
            &read_pattern<ScrollPattern, &::IScrollProvider::get_VerticalScrollPercent> },
        { UIA_ScrollHorizontalViewSizePropertyId, &ids::ScrollPatternIdentifiers::HorizontalViewSizeProperty,
            &read_pattern<ScrollPattern, &::IScrollProvider::get_HorizontalViewSize> },
        { UIA_ScrollVerticalViewSizePropertyId, &ids::ScrollPatternIdentifiers::VerticalViewSizeProperty,
            &read_pattern<ScrollPattern, &::IScrollProvider::get_VerticalViewSize> },
        { UIA_ScrollHorizontallyScrollablePropertyId, &ids::ScrollPatternIdentifiers::HorizontallyScrollableProperty,
            &read_pattern<ScrollPattern, &::IScrollProvider::get_HorizontallyScrollable, VT_BOOL> },
        { UIA_ScrollVerticallyScrollablePropertyId, &ids::ScrollPatternIdentifiers::VerticallyScrollableProperty,
            &read_pattern<ScrollPattern, &::IScrollProvider::get_VerticallyScrollable, VT_BOOL> },
        { UIA_ExpandCollapseExpandCollapseStatePropertyId, &ids::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty,
            &read_pattern<ExpandCollapsePattern, &::IExpandCollapseProvider::get_ExpandCollapseState> },
        { UIA_GridRowCountPropertyId, &ids::GridPatternIdentifiers::RowCountProperty,
            &read_pattern<GridPattern, &::IGridProvider::get_RowCount> },
        { UIA_GridColumnCountPropertyId, &ids::GridPatternIdentifiers::ColumnCountProperty,
            &read_pattern<GridPattern, &::IGridProvider::get_ColumnCount> },
        { UIA_GridItemRowPropertyId, &ids::GridItemPatternIdentifiers::RowProperty,
            &read_pattern<GridItemPattern, &::IGridItemProvider::get_Row> },
        { UIA_GridItemColumnPropertyId, &ids::GridItemPatternIdentifiers::ColumnProperty,
            &read_pattern<GridItemPattern, &::IGridItemProvider::get_Column> },
        { UIA_GridItemRowSpanPropertyId, &ids::GridItemPatternIdentifiers::RowSpanProperty,
            &read_pattern<GridItemPattern, &::IGridItemProvider::get_RowSpan> },
        { UIA_GridItemColumnSpanPropertyId, &ids::GridItemPatternIdentifiers::ColumnSpanProperty,
            &read_pattern<GridItemPattern, &::IGridItemProvider::get_ColumnSpan> },
        { UIA_GridItemContainingGridPropertyId, &ids::GridItemPatternIdentifiers::ContainingGridProperty,
            &read_pattern<GridItemPattern, &::IGridItemProvider::get_ContainingGrid> },
        { UIA_MultipleViewCurrentViewPropertyId, &ids::MultipleViewPatternIdentifiers::CurrentViewProperty,
            &read_pattern<MultipleViewPattern, &::IMultipleViewProvider::get_CurrentView> },
        { UIA_MultipleViewSupportedViewsPropertyId, &ids::MultipleViewPatternIdentifiers::SupportedViewsProperty,
            &read_pattern<MultipleViewPattern, &::IMultipleViewProvider::GetSupportedViews, VT_I4> },
        { UIA_WindowCanMaximizePropertyId, &ids::WindowPatternIdentifiers::CanMaximizeProperty,
            &read_pattern<WindowPattern, &::IWindowProvider::get_CanMaximize, VT_BOOL> },
        { UIA_WindowCanMinimizePropertyId, &ids::WindowPatternIdentifiers::CanMinimizeProperty,
            &read_pattern<WindowPattern, &::IWindowProvider::get_CanMinimize, VT_BOOL> },
        { UIA_WindowIsModalPropertyId, &ids::WindowPatternIdentifiers::IsModalProperty,
            &read_pattern<WindowPattern, &::IWindowProvider::get_IsModal, VT_BOOL> },
        { UIA_WindowWindowVisualStatePropertyId, &ids::WindowPatternIdentifiers::WindowVisualStateProperty,
            &read_pattern<WindowPattern, &::IWindowProvider::get_WindowVisualState> },
        { UIA_WindowWindowInteractionStatePropertyId, &ids::WindowPatternIdentifiers::WindowInteractionStateProperty,
            &read_pattern<WindowPattern, &::IWindowProvider::get_WindowInteractionState> },
        { UIA_WindowIsTopmostPropertyId, &ids::WindowPatternIdentifiers::IsTopmostProperty,
            &read_pattern<WindowPattern, &::IWindowProvider::get_IsTopmost, VT_BOOL> },
        { UIA_SelectionItemIsSelectedPropertyId, &ids::SelectionItemPatternIdentifiers::IsSelectedProperty,
            &read_pattern<SelectionItemPattern, &::ISelectionItemProvider::get_IsSelected, VT_BOOL> },
        { UIA_SelectionItemSelectionContainerPropertyId, &ids::SelectionItemPatternIdentifiers::SelectionContainerProperty,
            &read_pattern<SelectionItemPattern, &::ISelectionItemProvider::get_SelectionContainer> },
        { UIA_DockDockPositionPropertyId, &ids::DockPatternIdentifiers::DockPositionProperty,
            &read_pattern<DockPattern, &::IDockProvider::get_DockPosition> },
        { UIA_TableRowHeadersPropertyId, &ids::TablePatternIdentifiers::RowHeadersProperty,
            &read_pattern<TablePattern, &::ITableProvider::GetRowHeaders, VT_UNKNOWN> },
        { UIA_TableColumnHeadersPropertyId, &ids::TablePatternIdentifiers::ColumnHeadersProperty,
            &read_pattern<TablePattern, &::ITableProvider::GetColumnHeaders, VT_UNKNOWN> },
        { UIA_TableRowOrColumnMajorPropertyId, &ids::TablePatternIdentifiers::RowOrColumnMajorProperty,
            &read_pattern<TablePattern, &::ITableProvider::get_RowOrColumnMajor> },
        { UIA_TableItemRowHeaderItemsPropertyId, &ids::TableItemPatternIdentifiers::RowHeaderItemsProperty,
            &read_pattern<TableItemPattern, &::ITableItemProvider::GetRowHeaderItems, VT_UNKNOWN> },
        { UIA_TableItemColumnHeaderItemsPropertyId, &ids::TableItemPatternIdentifiers::ColumnHeaderItemsProperty,
            &read_pattern<TableItemPattern, &::ITableItemProvider::GetColumnHeaderItems, VT_UNKNOWN> },
        { UIA_ToggleToggleStatePropertyId, &ids::TogglePatternIdentifiers::ToggleStateProperty,
            &read_pattern<TogglePattern, &::IToggleProvider::get_ToggleState> },
        { UIA_TransformCanMovePropertyId, &ids::TransformPatternIdentifiers::CanMoveProperty,
            &read_pattern<TransformPattern, &::ITransformProvider::get_CanMove, VT_BOOL> },
        { UIA_TransformCanResizePropertyId, &ids::TransformPatternIdentifiers::CanResizeProperty,
            &read_pattern<TransformPattern, &::ITransformProvider::get_CanResize, VT_BOOL> },
        { UIA_TransformCanRotatePropertyId, &ids::TransformPatternIdentifiers::CanRotateProperty,
            &read_pattern<TransformPattern, &::ITransformProvider::get_CanRotate, VT_BOOL> },
        { UIA_Transform2CanZoomPropertyId, &ids::TransformPattern2Identifiers::CanZoomProperty,
            &read_pattern<Transform2Pattern, &::ITransformProvider2::get_CanZoom, VT_BOOL> },
        { UIA_Transform2ZoomLevelPropertyId, &ids::TransformPattern2Identifiers::ZoomLevelProperty,
            &read_pattern<Transform2Pattern, &::ITransformProvider2::get_ZoomLevel> },
        { UIA_Transform2ZoomMinimumPropertyId, &ids::TransformPattern2Identifiers::MinZoomProperty,
            &read_pattern<Transform2Pattern, &::ITransformProvider2::get_ZoomMinimum> },
        { UIA_Transform2ZoomMaximumPropertyId, &ids::TransformPattern2Identifiers::MaxZoomProperty,
            &read_pattern<Transform2Pattern, &::ITransformProvider2::get_ZoomMaximum> },
        { UIA_AnnotationAnnotationTypeIdPropertyId, &ids::AnnotationPatternIdentifiers::AnnotationTypeIdProperty,
            &read_pattern<AnnotationPattern, &::IAnnotationProvider::get_AnnotationTypeId> },
        { UIA_AnnotationAnnotationTypeNamePropertyId, &ids::AnnotationPatternIdentifiers::AnnotationTypeNameProperty,
            &read_pattern<AnnotationPattern, &::IAnnotationProvider::get_AnnotationTypeName> },
        { UIA_AnnotationAuthorPropertyId, &ids::AnnotationPatternIdentifiers::AuthorProperty,
            &read_pattern<AnnotationPattern, &::IAnnotationProvider::get_Author> },
        { UIA_AnnotationDateTimePropertyId, &ids::AnnotationPatternIdentifiers::DateTimeProperty,
            &read_pattern<AnnotationPattern, &::IAnnotationProvider::get_DateTime> },
        { UIA_AnnotationTargetPropertyId, &ids::AnnotationPatternIdentifiers::TargetProperty,
            &read_pattern<AnnotationPattern, &::IAnnotationProvider::get_Target> },
        { UIA_DragIsGrabbedPropertyId, &ids::DragPatternIdentifiers::IsGrabbedProperty,
            &read_pattern<DragPattern, &::IDragProvider::get_IsGrabbed, VT_BOOL> },
        { UIA_DragDropEffectPropertyId, &ids::DragPatternIdentifiers::DropEffectProperty,
            &read_pattern<DragPattern, &::IDragProvider::get_DropEffect> },
        { UIA_DragDropEffectsPropertyId, &ids::DragPatternIdentifiers::DropEffectsProperty,
            &read_pattern<DragPattern, &::IDragProvider::get_DropEffects, VT_BSTR> },
        { UIA_DragGrabbedItemsPropertyId, &ids::DragPatternIdentifiers::GrabbedItemsProperty,
            &read_pattern<DragPattern, &::IDragProvider::GetGrabbedItems, VT_UNKNOWN> },
        { UIA_DropTargetDropTargetEffectPropertyId, &ids::DropTargetPatternIdentifiers::DropTargetEffectProperty,
            &read_pattern<DropTargetPattern, &::IDropTargetProvider::get_DropTargetEffect> },
        { UIA_DropTargetDropTargetEffectsPropertyId, &ids::DropTargetPatternIdentifiers::DropTargetEffectsProperty,
            &read_pattern<DropTargetPattern, &::IDropTargetProvider::get_DropTargetEffects, VT_BSTR> },
        { UIA_SpreadsheetItemFormulaPropertyId, &ids::SpreadsheetItemPatternIdentifiers::FormulaProperty,
            &read_pattern<SpreadsheetItemPattern, &::ISpreadsheetItemProvider::get_Formula> },
        { UIA_SpreadsheetItemAnnotationObjectsPropertyId, nullptr,
            &read_pattern<SpreadsheetItemPattern, &::ISpreadsheetItemProvider::GetAnnotationObjects, VT_UNKNOWN> },
        { UIA_SpreadsheetItemAnnotationTypesPropertyId, nullptr,
            &read_pattern<SpreadsheetItemPattern, &::ISpreadsheetItemProvider::GetAnnotationTypes, VT_I4> },
        { UIA_StylesStyleIdPropertyId, &ids::StylesPatternIdentifiers::StyleIdProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_StyleId> },
        { UIA_StylesStyleNamePropertyId, &ids::StylesPatternIdentifiers::StyleNameProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_StyleName> },
        { UIA_StylesFillColorPropertyId, &ids::StylesPatternIdentifiers::FillColorProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_FillColor> },
        { UIA_StylesFillPatternStylePropertyId, &ids::StylesPatternIdentifiers::FillPatternStyleProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_FillPatternStyle> },
        { UIA_StylesShapePropertyId, &ids::StylesPatternIdentifiers::ShapeProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_Shape> },
        { UIA_StylesFillPatternColorPropertyId, &ids::StylesPatternIdentifiers::FillPatternColorProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_FillPatternColor> },
        { UIA_StylesExtendedPropertiesPropertyId, &ids::StylesPatternIdentifiers::ExtendedPropertiesProperty,
            &read_pattern<StylesPattern, &::IStylesProvider::get_ExtendedProperties> },
    };

    static automation::AutomationProperty property_for(PROPERTYID id)
    {
        if (!id) return nullptr;
        for (auto const& property : pattern_properties)
        {
            if (property.id == id && property.identifier) return property.identifier();
        }
        using Element = ids::AutomationElementIdentifiers;
        switch (id)
        {
        case UIA_AcceleratorKeyPropertyId: return Element::AcceleratorKeyProperty();
        case UIA_AccessKeyPropertyId: return Element::AccessKeyProperty();
        case UIA_AutomationIdPropertyId: return Element::AutomationIdProperty();
        case UIA_BoundingRectanglePropertyId: return Element::BoundingRectangleProperty();
        case UIA_ClassNamePropertyId: return Element::ClassNameProperty();
        case UIA_ClickablePointPropertyId: return Element::ClickablePointProperty();
        case UIA_ControlTypePropertyId: return Element::ControlTypeProperty();
        case UIA_HasKeyboardFocusPropertyId: return Element::HasKeyboardFocusProperty();
        case UIA_HelpTextPropertyId: return Element::HelpTextProperty();
        case UIA_IsContentElementPropertyId: return Element::IsContentElementProperty();
        case UIA_IsControlElementPropertyId: return Element::IsControlElementProperty();
        case UIA_IsEnabledPropertyId: return Element::IsEnabledProperty();
        case UIA_IsKeyboardFocusablePropertyId: return Element::IsKeyboardFocusableProperty();
        case UIA_IsOffscreenPropertyId: return Element::IsOffscreenProperty();
        case UIA_IsPasswordPropertyId: return Element::IsPasswordProperty();
        case UIA_IsRequiredForFormPropertyId: return Element::IsRequiredForFormProperty();
        case UIA_ItemStatusPropertyId: return Element::ItemStatusProperty();
        case UIA_ItemTypePropertyId: return Element::ItemTypeProperty();
        case UIA_LabeledByPropertyId: return Element::LabeledByProperty();
        case UIA_LocalizedControlTypePropertyId: return Element::LocalizedControlTypeProperty();
        case UIA_NamePropertyId: return Element::NameProperty();
        case UIA_OrientationPropertyId: return Element::OrientationProperty();
        case UIA_LiveSettingPropertyId: return Element::LiveSettingProperty();
        case UIA_ControllerForPropertyId: return Element::ControlledPeersProperty();
        case UIA_PositionInSetPropertyId: return Element::PositionInSetProperty();
        case UIA_SizeOfSetPropertyId: return Element::SizeOfSetProperty();
        case UIA_LevelPropertyId: return Element::LevelProperty();
        case UIA_AnnotationObjectsPropertyId: return Element::AnnotationsProperty();
        case UIA_LandmarkTypePropertyId: return Element::LandmarkTypeProperty();
        case UIA_LocalizedLandmarkTypePropertyId: return Element::LocalizedLandmarkTypeProperty();
        case UIA_IsPeripheralPropertyId: return Element::IsPeripheralProperty();
        case UIA_IsDataValidForFormPropertyId: return Element::IsDataValidForFormProperty();
        case UIA_FullDescriptionPropertyId: return Element::FullDescriptionProperty();
        case UIA_DescribedByPropertyId: return Element::DescribedByProperty();
        case UIA_FlowsToPropertyId: return Element::FlowsToProperty();
        case UIA_FlowsFromPropertyId: return Element::FlowsFromProperty();
        case UIA_CulturePropertyId: return Element::CultureProperty();
        case UIA_HeadingLevelPropertyId: return Element::HeadingLevelProperty();
        case UIA_IsDialogPropertyId: return Element::IsDialogProperty();
        default: throw hresult_invalid_argument();
        }
    }

    static void pattern_property(ProviderTarget const& target, Peer const& peer, PROPERTYID id, Variant& value)
    {
        for (auto const& entry : pattern_entries)
        {
            if (entry.available == id)
            {
                value.set(entry.supported(peer));
                return;
            }
        }
        for (auto const& property : pattern_properties)
        {
            if (property.id == id)
            {
                property.read(target, peer, value);
                return;
            }
        }
    }

    using HwndInterop = peers::implementation::IAutomationPeerHwndInterop;

    // A child HWND may be queried before UIA has navigated to its XAML peer.
    // Walk the live automation tree, including the root itself, and stop at
    // native hosts. Custom GetChildren implementations can return cycles.
    static Peer peer_for_window(Peer const& root, HWND window)
    {
        std::vector<Peer> pending{ root };
        std::unordered_set<Peer> visited;
        while (!pending.empty())
        {
            auto peer = std::move(pending.back());
            pending.pop_back();
            if (!peer || !visited.insert(peer).second) continue;
            if (auto interop = peer.try_as<HwndInterop>())
            {
                bool matches{};
                check_hresult(interop->IsCorrectPeerForHwnd(window, &matches));
                if (matches) return peer;
            }
            else if (auto children = peer.GetChildren())
            {
                for (auto const& child : children) pending.push_back(child);
            }
        }
        return nullptr;
    }

    template<bool Root>
    struct Fragment : implements<Fragment<Root>, ::IRawElementProviderSimple2, ::IRawElementProviderFragment,
        std::conditional_t<Root, ::IRawElementProviderFragmentRoot, no_weak_ref>,
        std::conditional_t<Root, ::IRawElementProviderHwndOverride, no_weak_ref>, IProjectionSource, non_agile>,
        ProviderTarget
    {
        Fragment(std::shared_ptr<AutomationConnection> const& connection, Peer const& peer) :
            ProviderTarget{ connection, peer }, hostsWindow(bool(peer.try_as<HwndInterop>())) {}

        // Only the peer's interface set is stable. The browser provider can
        // appear after initialization or change after a process restart.
        bool const hostsWindow;

        Simple window_provider(Peer const& peer) const
        {
            Simple provider;
            if (hostsWindow) check_hresult(peer.as<HwndInterop>()->GetRawElementProviderSimple(provider.put()));
            return provider;
        }

        void* find_interface(guid const& id) const noexcept override
        {
            using Adapter = typename Fragment::implements_type;
            if (is_guid_of<::IRawElementProviderSimple>(id))
                return Adapter::find_interface(guid_of<::IRawElementProviderSimple2>());
            return Adapter::find_interface(id);
        }

        HRESULT STDMETHODCALLTYPE ShowContextMenu() noexcept final
        {
            return with_peer([](auto&, Peer const& peer) { peer.ShowContextMenu(); });
        }

        HRESULT STDMETHODCALLTYPE GetProjection(::IUnknown** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto&, Peer const& peer) { *result = peer.as<::IUnknown>().detach(); });
        }

        HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions* value) noexcept final
        {
            if (!value) return E_POINTER;
            *value = ProviderOptions(ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading);
            if (!hostsWindow) return S_OK;
            return with_peer([&](auto&, Peer const& peer)
            {
                if (auto provider = window_provider(peer)) check_hresult(provider->get_ProviderOptions(value));
            });
        }

        HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(::IRawElementProviderSimple** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                if (auto provider = window_provider(peer)) check_hresult(provider->get_HostRawElementProvider(result));
                else if constexpr (Root) check_hresult(UiaHostProviderFromHwnd(live.window, result));
            });
        }

        HRESULT STDMETHODCALLTYPE GetOverrideProviderForHwnd(HWND window, ::IRawElementProviderSimple** result) noexcept
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](AutomationConnection& live, Peer const& root)
            {
                if (!window || window == live.window) return;
                if (auto peer = peer_for_window(root, window))
                {
                    auto owner = peer_owner(peer);
                    if (owner && owner.XamlRoot() == live.root.get()) *result = live.provider(peer).detach();
                }
            });
        }

        HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID id, ::IUnknown** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto&, Peer const& peer)
            {
                if (auto provider = window_provider(peer))
                {
                    check_hresult(provider->GetPatternProvider(id, result));
                    return;
                }
                for (auto const& entry : pattern_entries)
                {
                    if (entry.id == id)
                    {
                        *result = entry.resolve(*this, peer);
                        break;
                    }
                }
            });
        }

        HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID id, VARIANT* result) noexcept final
        {
            if (!result) return E_POINTER;
            VariantInit(result);
            return with_peer([&](auto& live, Peer const& peer)
            {
                if (auto provider = window_provider(peer))
                {
                    Variant native;
                    auto hr = provider->GetPropertyValue(id, &native);
                    if (hr != E_NOTIMPL)
                    {
                        check_hresult(hr);
                        native.detach_to(result);
                        return;
                    }
                    // Only XAML-owned properties fall back to the peer. Leave
                    // other properties empty for the default HWND provider.
                    switch (id)
                    {
                    case UIA_ClassNamePropertyId:
                    case UIA_IsOffscreenPropertyId:
                    case UIA_AutomationIdPropertyId:
                    case UIA_ControllerForPropertyId:
                    case UIA_ClickablePointPropertyId:
                    case UIA_IsControlElementPropertyId:
                    case UIA_IsContentElementPropertyId:
                    case UIA_NamePropertyId: break;
                    default: return;
                    }
                }
                Variant value;
                switch (id)
                {
                case UIA_FrameworkIdPropertyId: value.set(hstring(L"WinUI")); break;
                case UIA_ProcessIdPropertyId: value.set(int(GetCurrentProcessId())); break;
                case UIA_ControlTypePropertyId: value.set(int(UIA_ButtonControlTypeId) + int(peer.GetAutomationControlType())); break;
                case UIA_LabeledByPropertyId:
                    if (auto label = peer.GetLabeledBy())
                    {
                        value.punkVal = live.provider(label).detach();
                        value.vt = VT_UNKNOWN;
                    }
                    break;
                case UIA_BoundingRectanglePropertyId:
                {
                    UiaRect rect{};
                    check_hresult(get_BoundingRectangle(&rect));
                    value.array(VT_R8, doubles(std::array{ rect.left, rect.top, rect.width, rect.height }));
                    break;
                }
                case UIA_ClickablePointPropertyId:
                {
                    auto point = peer.GetClickablePoint();
                    if (std::isfinite(point.X) && std::isfinite(point.Y))
                    {
                        auto origin = live.origin();
                        double scale = live.root.get().RasterizationScale();
                        value.array(VT_R8, doubles(std::array{ origin.x + point.X * scale, origin.y + point.Y * scale }));
                    }
                    break;
                }
                case UIA_ControllerForPropertyId:
                    if (auto peers = peer.GetControlledPeers()) value.array(VT_UNKNOWN, providers(live, peers));
                    break;
                case UIA_DescribedByPropertyId:
                case UIA_FlowsToPropertyId:
                case UIA_FlowsFromPropertyId:
                {
                    auto overrides = peer.as<peers::IAutomationPeerOverrides>();
                    auto related = id == UIA_DescribedByPropertyId ? overrides.GetDescribedByCore() :
                        id == UIA_FlowsToPropertyId ? overrides.GetFlowsToCore() : overrides.GetFlowsFromCore();
                    if (related)
                    {
                        std::vector<Peer> items;
                        for (auto const& item : related) items.push_back(item);
                        value.array(VT_UNKNOWN, providers(live, items));
                    }
                    break;
                }
                case UIA_AnnotationTypesPropertyId:
                case UIA_AnnotationObjectsPropertyId:
                    if (auto annotations = peer.GetAnnotations())
                    {
                        if (id == UIA_AnnotationTypesPropertyId)
                        {
                            std::vector<int> types;
                            for (auto const& item : annotations) types.push_back(int(item.Type()));
                            value.array(VT_I4, integers(types));
                        }
                        else
                        {
                            std::vector<Peer> items;
                            for (auto const& item : annotations)
                                if (auto annotation = item.Peer()) items.push_back(annotation);
                            value.array(VT_UNKNOWN, providers(live, items));
                        }
                    }
                    break;
                case UIA_NamePropertyId: value.set(peer.GetName()); break;
                case UIA_ClassNamePropertyId: value.set(peer.GetClassName()); break;
                case UIA_AutomationIdPropertyId: value.set(peer.GetAutomationId()); break;
                case UIA_HelpTextPropertyId: value.set(peer.GetHelpText()); break;
                case UIA_AccessKeyPropertyId: value.set(peer.GetAccessKey()); break;
                case UIA_AcceleratorKeyPropertyId: value.set(peer.GetAcceleratorKey()); break;
                case UIA_ItemStatusPropertyId: value.set(peer.GetItemStatus()); break;
                case UIA_ItemTypePropertyId: value.set(peer.GetItemType()); break;
                case UIA_LocalizedControlTypePropertyId: value.set(peer.GetLocalizedControlType()); break;
                case UIA_FullDescriptionPropertyId: value.set(peer.GetFullDescription()); break;
                case UIA_LocalizedLandmarkTypePropertyId: value.set(peer.GetLocalizedLandmarkType()); break;
                case UIA_PositionInSetPropertyId: value.set(peer.GetPositionInSet()); break;
                case UIA_SizeOfSetPropertyId: value.set(peer.GetSizeOfSet()); break;
                case UIA_CulturePropertyId: value.set(peer.GetCulture()); break;
                case UIA_LevelPropertyId: value.set(peer.GetLevel()); break;
                case UIA_IsControlElementPropertyId: value.set(peer.IsControlElement()); break;
                case UIA_IsContentElementPropertyId: value.set(peer.IsContentElement()); break;
                case UIA_IsEnabledPropertyId: value.set(peer.IsEnabled()); break;
                case UIA_IsOffscreenPropertyId: value.set(peer.IsOffscreen()); break;
                case UIA_IsPasswordPropertyId: value.set(peer.IsPassword()); break;
                case UIA_HasKeyboardFocusPropertyId: value.set(peer.HasKeyboardFocus()); break;
                case UIA_IsKeyboardFocusablePropertyId: value.set(peer.IsKeyboardFocusable()); break;
                case UIA_IsRequiredForFormPropertyId: value.set(peer.IsRequiredForForm()); break;
                case UIA_IsDialogPropertyId: value.set(peer.IsDialog()); break;
                case UIA_IsPeripheralPropertyId: value.set(peer.IsPeripheral()); break;
                case UIA_IsDataValidForFormPropertyId: value.set(peer.IsDataValidForForm()); break;
                case UIA_OrientationPropertyId: value.set(int(peer.GetOrientation())); break;
                case UIA_LiveSettingPropertyId: value.set(int(peer.GetLiveSetting())); break;
                case UIA_LandmarkTypePropertyId:
                {
                    auto type = int(peer.GetLandmarkType());
                    value.set(type ? int(UIA_CustomLandmarkTypeId) + type - 1 : 0);
                    break;
                }
                case UIA_HeadingLevelPropertyId: value.set(int(HeadingLevel_None) + int(peer.GetHeadingLevel())); break;
                default: pattern_property(*this, peer, id, value); break;
                }
                value.detach_to(result);
            });
        }

        HRESULT STDMETHODCALLTYPE Navigate(NavigateDirection direction, ::IRawElementProviderFragment** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto next = native_element(live, peer.Navigate(peers::AutomationNavigationDirection(direction)));
                if (next) *result = next.template as<::IRawElementProviderFragment>().detach();
            });
        }

        HRESULT STDMETHODCALLTYPE GetRuntimeId(SAFEARRAY** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto&, Peer const& peer)
            {
                if constexpr (!Root)
                {
                    // The default HWND provider supplies the native runtime ID.
                    if (window_provider(peer)) return;
                    Array ids(VT_I4, 2);
                    int prefix = UiaAppendRuntimeId;
                    int id = runtime_id(peer);
                    ids.put(0, &prefix);
                    ids.put(1, &id);
                    *result = ids.detach();
                }
            });
        }

        HRESULT STDMETHODCALLTYPE get_BoundingRectangle(UiaRect* result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = {};
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto r = peer.GetBoundingRectangle();
                auto origin = live.origin();
                auto scale = live.root.get().RasterizationScale();
                *result = { origin.x + scale * r.X, origin.y + scale * r.Y, scale * r.Width, scale * r.Height };
            });
        }

        HRESULT STDMETHODCALLTYPE GetEmbeddedFragmentRoots(SAFEARRAY** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE SetFocus() noexcept final
        {
            return with_peer([](auto&, Peer const& peer) { peer.SetFocus(); });
        }

        HRESULT STDMETHODCALLTYPE get_FragmentRoot(::IRawElementProviderFragmentRoot** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto& live, auto const&) { *result = live.provider(live.root_peer()).template as<::IRawElementProviderFragmentRoot>().detach(); });
        }

        HRESULT STDMETHODCALLTYPE ElementProviderFromPoint(double x, double y, ::IRawElementProviderFragment** result) noexcept
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                auto child = native_element(live, peer.GetElementFromPoint(live.client_point(x, y)));
                if (child) *result = child.template as<::IRawElementProviderFragment>().detach();
            });
        }
        HRESULT STDMETHODCALLTYPE GetFocus(::IRawElementProviderFragment** result) noexcept
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return with_peer([&](auto& live, Peer const& peer)
            {
                if (auto child = native_element(live, peer.GetFocusedElement()))
                    *result = child.template as<::IRawElementProviderFragment>().detach();
            });
        }
    };

    Simple AutomationConnection::provider(Peer const& peer)
    {
        if (!peer || !window) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        auto id = runtime_id(peer);
        if (auto it = providers.find(id); it != providers.end()) return it->second;
        auto result = peer == root_peer() ? make<Fragment<true>>(shared_from_this(), peer) :
            make<Fragment<false>>(shared_from_this(), peer);
        return providers.emplace(id, result).first->second;
    }

    static LRESULT CALLBACK accessibility_proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l,
        UINT_PTR id, DWORD_PTR data) noexcept
    {
        auto connection = reinterpret_cast<AutomationConnection*>(data);
        if (msg == WM_GETOBJECT && LONG(l) == UiaRootObjectId)
        {
            try
            {
                auto pin = connection->shared_from_this();
                if (auto peer = pin->root_peer())
                    return UiaReturnRawElementProvider(hwnd, w, l, pin->provider(peer).get());
            }
            catch (...) { return 0; }
        }
        if (msg == WM_NCDESTROY)
        {
            RemoveWindowSubclass(hwnd, accessibility_proc, id);
            connection->window = nullptr;
        }
        return DefSubclassProc(hwnd, msg, w, l);
    }

    std::shared_ptr<AutomationConnection> attach_automation(HWND window, xaml::XamlRoot const& root)
    {
        auto state = std::make_shared<AutomationConnection>();
        state->window = window;
        state->root = root;
        auto data = reinterpret_cast<DWORD_PTR>(state.get());
        check_bool(SetWindowSubclass(window, accessibility_proc, data, data));
        return state;
    }

    void detach_automation(std::shared_ptr<AutomationConnection>& state)
    {
        auto pin = std::move(state);
        if (!pin) return;
        if (auto hwnd = std::exchange(pin->window, nullptr))
        {
            RemoveWindowSubclass(hwnd, accessibility_proc, reinterpret_cast<UINT_PTR>(pin.get()));
            UiaReturnRawElementProvider(hwnd, 0, 0, nullptr);
        }
        auto providers = std::move(pin->providers);
        for (auto& [id, provider] : providers) UiaDisconnectProvider(provider.get());
    }

    void automation_disconnected(Visual const& value)
    {
        auto& node = Node::node(value);
        auto host = node.host();
        auto live = host ? host->automation : nullptr;
        if (!live) return;
        if (auto peer = node.peer.get())
        {
            auto entry = live->providers.extract(runtime_id(peer));
            if (entry) UiaDisconnectProvider(entry.mapped().get());
        }
    }

    static Simple event_provider(Peer peer, std::shared_ptr<AutomationConnection>* connection = nullptr)
    {
        if (!UiaClientsAreListening()) return {};
        while (auto source = peer.EventsSource()) peer = source;
        auto owner = peer_owner(peer);
        auto host = owner ? Node::node(owner).host() : nullptr;
        if (!host || !host->automation || !host->automation->window) return {};
        auto live = host->automation;
        if (connection) *connection = live;
        return live->provider(peer);
    }

    static void event_value(AutomationConnection& live, Variant& result, Object const& value)
    {
        using namespace winrt::Windows::Foundation;
        using Collections::IVectorView;
        result.set(value);
        if (!value || result.vt != VT_EMPTY) return;
        if (auto peer = value.try_as<Peer>()) result.object(live.provider(peer).detach());
        else if (auto raw = value.try_as<Raw>()) result.object(live.provider(raw).detach());
        else if (auto peers = value.try_as<IVectorView<Peer>>()) result.array(VT_UNKNOWN, providers(live, peers));
        else if (auto elements = value.try_as<IVectorView<Raw>>()) result.array(VT_UNKNOWN, providers(live, elements));
        else if (auto items = value.try_as<IVectorView<int32_t>>()) result.array(VT_I4, integers(items));
        else if (auto texts = value.try_as<IVectorView<hstring>>()) result.array(VT_BSTR, strings(texts));
        else if (auto numbers = value.try_as<IVectorView<double>>()) result.array(VT_R8, doubles(numbers));
        else if (auto list = value.try_as<IPropertyValue>())
        {
            switch (list.Type())
            {
            case PropertyType::StringArray:
            {
                com_array<hstring> texts;
                list.GetStringArray(texts);
                result.array(VT_BSTR, strings(texts));
                break;
            }
            case PropertyType::Int32Array:
            {
                com_array<int32_t> ids;
                list.GetInt32Array(ids);
                result.array(VT_I4, integers(ids));
                break;
            }
            case PropertyType::DoubleArray:
            {
                com_array<double> numbers;
                list.GetDoubleArray(numbers);
                result.array(VT_R8, doubles(numbers));
                break;
            }
            case PropertyType::InspectableArray:
            {
                com_array<Object> objects;
                list.GetInspectableArray(objects);
                result.array(VT_UNKNOWN, native_array(VT_UNKNOWN, objects, [&](Array& array, LONG index, Object const& item)
                {
                    array.put(index, native_element(live, item).get());
                }));
                break;
            }
            }
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    Automation::AutomationProperty AutomationElementIdentifiers::AcceleratorKeyProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AcceleratorKeyPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AccessKeyProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AccessKeyPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AutomationIdProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AutomationIdPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::BoundingRectangleProperty()
    {
        static auto value = make<AutomationProperty>(UIA_BoundingRectanglePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ClassNameProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ClassNamePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ClickablePointProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ClickablePointPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ControlTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ControlTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HasKeyboardFocusProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HasKeyboardFocusPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HelpTextProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HelpTextPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsContentElementProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsContentElementPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsControlElementProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsControlElementPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsEnabledProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsEnabledPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsKeyboardFocusableProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsKeyboardFocusablePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsOffscreenProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsOffscreenPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsPasswordProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsPasswordPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsRequiredForFormProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsRequiredForFormPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ItemStatusProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ItemStatusPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ItemTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ItemTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LabeledByProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LabeledByPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LocalizedControlTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LocalizedControlTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::NameProperty()
    {
        static auto value = make<AutomationProperty>(UIA_NamePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::OrientationProperty()
    {
        static auto value = make<AutomationProperty>(UIA_OrientationPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LiveSettingProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LiveSettingPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ControlledPeersProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ControllerForPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::PositionInSetProperty()
    {
        static auto value = make<AutomationProperty>(UIA_PositionInSetPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::SizeOfSetProperty()
    {
        static auto value = make<AutomationProperty>(UIA_SizeOfSetPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LevelProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LevelPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AnnotationsProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AnnotationObjectsPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LandmarkTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LandmarkTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LocalizedLandmarkTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LocalizedLandmarkTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsPeripheralProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsPeripheralPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsDataValidForFormProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsDataValidForFormPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FullDescriptionProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FullDescriptionPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::DescribedByProperty()
    {
        static auto value = make<AutomationProperty>(UIA_DescribedByPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FlowsToProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FlowsToPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FlowsFromProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FlowsFromPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::CultureProperty()
    {
        static auto value = make<AutomationProperty>(UIA_CulturePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HeadingLevelProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HeadingLevelPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsDialogProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsDialogPropertyId);
        return value;
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using namespace mux::runtime;

    static int automation_event(AutomationEvents event)
    {
        static constexpr int events[] = {
            UIA_ToolTipOpenedEventId,
            UIA_ToolTipClosedEventId,
            UIA_MenuOpenedEventId,
            UIA_MenuClosedEventId,
            UIA_AutomationFocusChangedEventId,
            UIA_Invoke_InvokedEventId,
            UIA_SelectionItem_ElementAddedToSelectionEventId,
            UIA_SelectionItem_ElementRemovedFromSelectionEventId,
            UIA_SelectionItem_ElementSelectedEventId,
            UIA_Selection_InvalidatedEventId,
            UIA_Text_TextSelectionChangedEventId,
            UIA_Text_TextChangedEventId,
            UIA_AsyncContentLoadedEventId,
            UIA_AutomationPropertyChangedEventId,
            UIA_StructureChangedEventId,
            UIA_Drag_DragStartEventId,
            UIA_Drag_DragCancelEventId,
            UIA_Drag_DragCompleteEventId,
            UIA_DropTarget_DragEnterEventId,
            UIA_DropTarget_DragLeaveEventId,
            UIA_DropTarget_DroppedEventId,
            UIA_LiveRegionChangedEventId,
            UIA_InputReachedTargetEventId,
            UIA_InputReachedOtherElementEventId,
            UIA_InputDiscardedEventId,
            UIA_Window_WindowClosedEventId,
            UIA_Window_WindowOpenedEventId,
            UIA_TextEdit_ConversionTargetChangedEventId,
            UIA_TextEdit_TextChangedEventId,
            UIA_LayoutInvalidatedEventId,
            UIA_NotificationEventId,
        };
        if (uint32_t(event) >= std::size(events)) throw hresult_invalid_argument();
        return events[uint32_t(event)];
    }

    bool AutomationPeer::ListenerExists(AutomationEvents const& event)
    {
        return automation_event(event) && UiaClientsAreListening();
    }

    void AutomationPeer::RaiseAutomationEvent(AutomationEvents const& event)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
            check_hresult(UiaRaiseAutomationEvent(provider.get(), automation_event(event)));
    }

    void AutomationPeer::InvalidatePeer()
    {
        RaiseAutomationEvent(AutomationEvents::LayoutInvalidated);
    }

    void AutomationPeer::RaisePropertyChangedEvent(Automation::AutomationProperty const& property,
        Object const& oldValue, Object const& newValue)
    {
        if (!property) throw hresult_invalid_argument();
        std::shared_ptr<AutomationConnection> live;
        if (auto provider = event_provider(get_strong().as<Peer>(), &live))
        {
            Variant before, after;
            event_value(*live, before, oldValue);
            event_value(*live, after, newValue);
            auto id = get_self<Automation::implementation::AutomationProperty>(property)->id;
            check_hresult(UiaRaiseAutomationPropertyChangedEvent(provider.get(), id, before, after));
        }
    }

    void AutomationPeer::RaiseStructureChangedEvent(AutomationStructureChangeType const& change, Peer const& child)
    {
        if (uint32_t(change) > uint32_t(AutomationStructureChangeType::ChildrenReordered))
            throw hresult_error(E_UNEXPECTED);
        auto removed = change == AutomationStructureChangeType::ChildRemoved;
        if (removed && !child) throw hresult_error(E_POINTER);

        auto provider = event_provider(get_strong().as<Peer>());
        if (!provider) return;
        auto type = ::StructureChangeType(change);
        if (removed)
        {
            int ids[]{ UiaAppendRuntimeId, runtime_id(child) };
            check_hresult(UiaRaiseStructureChangedEvent(provider.get(), type, ids, static_cast<int>(std::size(ids))));
        }
        else check_hresult(UiaRaiseStructureChangedEvent(provider.get(), type, nullptr, 0));
    }

    void AutomationPeer::RaiseTextEditTextChangedEvent(Automation::AutomationTextEditChangeType const& change,
        collections::IVectorView<hstring> const& data)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
        {
            Array values(VT_BSTR, data.Size());
            LONG i{};
            for (auto const& text : data)
            {
                Variant value;
                value.set(text);
                values.put(i++, value.bstrVal);
            }
            check_hresult(UiaRaiseTextEditTextChangedEvent(provider.get(), ::TextEditChangeType(change), values.value));
        }
    }

    void AutomationPeer::RaiseNotificationEvent(AutomationNotificationKind const& kind,
        AutomationNotificationProcessing const& processing, hstring const& display, hstring const& activity)
    {
        if (auto provider = event_provider(get_strong().as<Peer>()))
        {
            Variant text, id;
            text.set(display);
            id.set(activity);
            check_hresult(UiaRaiseNotificationEvent(provider.get(), ::NotificationKind(kind),
                ::NotificationProcessing(processing), text.bstrVal, id.bstrVal));
        }
    }

    void AutomationPeer::ShowContextMenuCore()
    {
        auto value = owner.get();
        if (!value) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        if (auto flyout = value.ContextFlyout()) flyout.ShowAt(value.as<Xaml::FrameworkElement>());
        else if (auto host = Node::node(value).host(); host && host->window)
        {
            auto hwnd = host->window;
            PostMessageW(hwnd, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(hwnd), LPARAM(-1));
        }
    }
}

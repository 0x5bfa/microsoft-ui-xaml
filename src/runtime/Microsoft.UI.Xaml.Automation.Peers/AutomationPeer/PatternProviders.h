// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Provider.h"

namespace mux::runtime
{
    static automation::AutomationProperty property_for(PROPERTYID id);

    struct InvokePattern : PatternAdapter<InvokePattern, ::IInvokeProvider, patterns::IInvokeProvider, Pattern::Invoke>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Invoke() noexcept final
        {
            return call([](auto const& p) { p.Invoke(); });
        }
    };

    struct SelectionPattern : PatternAdapter<SelectionPattern, ::ISelectionProvider, patterns::ISelectionProvider, Pattern::Selection>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetSelection(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetSelection);
        }

        HRESULT STDMETHODCALLTYPE get_CanSelectMultiple(BOOL* result) noexcept final
        {
            return read(result, &Provider::CanSelectMultiple);
        }

        HRESULT STDMETHODCALLTYPE get_IsSelectionRequired(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsSelectionRequired);
        }
    };

    struct ValuePattern : PatternAdapter<ValuePattern, ::IValueProvider, patterns::IValueProvider, Pattern::Value>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE SetValue(LPCWSTR value) noexcept final
        {
            if (!value) return E_INVALIDARG;
            return call([&](auto const& p) { p.SetValue(hstring(value)); });
        }

        HRESULT STDMETHODCALLTYPE get_Value(BSTR* result) noexcept final
        {
            return read(result, &Provider::Value);
        }

        HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsReadOnly);
        }
    };

    struct RangeValuePattern : PatternAdapter<RangeValuePattern, ::IRangeValueProvider, patterns::IRangeValueProvider, Pattern::RangeValue>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE SetValue(double value) noexcept final
        {
            return call([&](auto const& p) { p.SetValue(value); });
        }

        HRESULT STDMETHODCALLTYPE get_Value(double* result) noexcept final
        {
            return read(result, &Provider::Value);
        }

        HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsReadOnly);
        }

        HRESULT STDMETHODCALLTYPE get_Maximum(double* result) noexcept final
        {
            return read(result, &Provider::Maximum);
        }

        HRESULT STDMETHODCALLTYPE get_Minimum(double* result) noexcept final
        {
            return read(result, &Provider::Minimum);
        }

        HRESULT STDMETHODCALLTYPE get_LargeChange(double* result) noexcept final
        {
            return read(result, &Provider::LargeChange);
        }

        HRESULT STDMETHODCALLTYPE get_SmallChange(double* result) noexcept final
        {
            return read(result, &Provider::SmallChange);
        }
    };

    struct ScrollPattern : PatternAdapter<ScrollPattern, ::IScrollProvider, patterns::IScrollProvider, Pattern::Scroll>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Scroll(::ScrollAmount horizontal, ::ScrollAmount vertical) noexcept final
        {
            return call([&](auto const& p) { p.Scroll(automation::ScrollAmount(horizontal), automation::ScrollAmount(vertical)); });
        }

        HRESULT STDMETHODCALLTYPE SetScrollPercent(double horizontal, double vertical) noexcept final
        {
            return call([&](auto const& p) { p.SetScrollPercent(horizontal, vertical); });
        }

        HRESULT STDMETHODCALLTYPE get_HorizontalScrollPercent(double* result) noexcept final
        {
            return read(result, &Provider::HorizontalScrollPercent);
        }

        HRESULT STDMETHODCALLTYPE get_VerticalScrollPercent(double* result) noexcept final
        {
            return read(result, &Provider::VerticalScrollPercent);
        }

        HRESULT STDMETHODCALLTYPE get_HorizontalViewSize(double* result) noexcept final
        {
            return read(result, &Provider::HorizontalViewSize);
        }

        HRESULT STDMETHODCALLTYPE get_VerticalViewSize(double* result) noexcept final
        {
            return read(result, &Provider::VerticalViewSize);
        }

        HRESULT STDMETHODCALLTYPE get_HorizontallyScrollable(BOOL* result) noexcept final
        {
            return read(result, &Provider::HorizontallyScrollable);
        }

        HRESULT STDMETHODCALLTYPE get_VerticallyScrollable(BOOL* result) noexcept final
        {
            return read(result, &Provider::VerticallyScrollable);
        }
    };

    struct ScrollItemPattern : PatternAdapter<ScrollItemPattern, ::IScrollItemProvider, patterns::IScrollItemProvider, Pattern::ScrollItem>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE ScrollIntoView() noexcept final
        {
            return call([](auto const& p) { p.ScrollIntoView(); });
        }
    };

    struct ExpandCollapsePattern : PatternAdapter<ExpandCollapsePattern, ::IExpandCollapseProvider, patterns::IExpandCollapseProvider, Pattern::ExpandCollapse>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Expand() noexcept final
        {
            return call([](auto const& p) { p.Expand(); });
        }

        HRESULT STDMETHODCALLTYPE Collapse() noexcept final
        {
            return call([](auto const& p) { p.Collapse(); });
        }

        HRESULT STDMETHODCALLTYPE get_ExpandCollapseState(::ExpandCollapseState* result) noexcept final
        {
            return read(result, &Provider::ExpandCollapseState);
        }
    };

    struct GridPattern : PatternAdapter<GridPattern, ::IGridProvider, patterns::IGridProvider, Pattern::Grid>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetItem(int row, int column, ::IRawElementProviderSimple** result) noexcept final
        {
            return read(result, [=](auto const& p) { return p.GetItem(row, column); });
        }

        HRESULT STDMETHODCALLTYPE get_RowCount(int* result) noexcept final
        {
            return read(result, &Provider::RowCount);
        }

        HRESULT STDMETHODCALLTYPE get_ColumnCount(int* result) noexcept final
        {
            return read(result, &Provider::ColumnCount);
        }
    };

    struct GridItemPattern : PatternAdapter<GridItemPattern, ::IGridItemProvider, patterns::IGridItemProvider, Pattern::GridItem>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_Row(int* result) noexcept final
        {
            return read(result, &Provider::Row);
        }

        HRESULT STDMETHODCALLTYPE get_Column(int* result) noexcept final
        {
            return read(result, &Provider::Column);
        }

        HRESULT STDMETHODCALLTYPE get_RowSpan(int* result) noexcept final
        {
            return read(result, &Provider::RowSpan);
        }

        HRESULT STDMETHODCALLTYPE get_ColumnSpan(int* result) noexcept final
        {
            return read(result, &Provider::ColumnSpan);
        }

        HRESULT STDMETHODCALLTYPE get_ContainingGrid(::IRawElementProviderSimple** result) noexcept final
        {
            return read(result, &Provider::ContainingGrid);
        }
    };

    struct MultipleViewPattern : PatternAdapter<MultipleViewPattern, ::IMultipleViewProvider, patterns::IMultipleViewProvider, Pattern::MultipleView>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetViewName(int id, BSTR* result) noexcept final
        {
            return read(result, [=](auto const& p) { return p.GetViewName(id); });
        }

        HRESULT STDMETHODCALLTYPE SetCurrentView(int id) noexcept final
        {
            return call([&](auto const& p) { p.SetCurrentView(id); });
        }

        HRESULT STDMETHODCALLTYPE get_CurrentView(int* result) noexcept final
        {
            return read(result, &Provider::CurrentView);
        }

        HRESULT STDMETHODCALLTYPE GetSupportedViews(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetSupportedViews);
        }
    };

    struct WindowPattern : PatternAdapter<WindowPattern, ::IWindowProvider, patterns::IWindowProvider, Pattern::Window>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE SetVisualState(::WindowVisualState state) noexcept final
        {
            return call([&](auto const& p) { p.SetVisualState(automation::WindowVisualState(state)); });
        }

        HRESULT STDMETHODCALLTYPE Close() noexcept final
        {
            return call([](auto const& p) { p.Close(); });
        }

        HRESULT STDMETHODCALLTYPE WaitForInputIdle(int milliseconds, BOOL* result) noexcept final
        {
            return read(result, [=](auto const& p) { return p.WaitForInputIdle(milliseconds); });
        }

        HRESULT STDMETHODCALLTYPE get_CanMaximize(BOOL* result) noexcept final
        {
            return read(result, &Provider::Maximizable);
        }

        HRESULT STDMETHODCALLTYPE get_CanMinimize(BOOL* result) noexcept final
        {
            return read(result, &Provider::Minimizable);
        }

        HRESULT STDMETHODCALLTYPE get_IsModal(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsModal);
        }

        HRESULT STDMETHODCALLTYPE get_WindowVisualState(::WindowVisualState* result) noexcept final
        {
            return read(result, &Provider::VisualState);
        }

        HRESULT STDMETHODCALLTYPE get_WindowInteractionState(::WindowInteractionState* result) noexcept final
        {
            return read(result, &Provider::InteractionState);
        }

        HRESULT STDMETHODCALLTYPE get_IsTopmost(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsTopmost);
        }
    };

    struct SelectionItemPattern : PatternAdapter<SelectionItemPattern, ::ISelectionItemProvider, patterns::ISelectionItemProvider, Pattern::SelectionItem>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Select() noexcept final
        {
            return call([](auto const& p) { p.Select(); });
        }

        HRESULT STDMETHODCALLTYPE AddToSelection() noexcept final
        {
            return call([](auto const& p) { p.AddToSelection(); });
        }

        HRESULT STDMETHODCALLTYPE RemoveFromSelection() noexcept final
        {
            return call([](auto const& p) { p.RemoveFromSelection(); });
        }

        HRESULT STDMETHODCALLTYPE get_IsSelected(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsSelected);
        }

        HRESULT STDMETHODCALLTYPE get_SelectionContainer(::IRawElementProviderSimple** result) noexcept final
        {
            return read(result, &Provider::SelectionContainer);
        }
    };

    struct DockPattern : PatternAdapter<DockPattern, ::IDockProvider, patterns::IDockProvider, Pattern::Dock>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE SetDockPosition(::DockPosition position) noexcept final
        {
            return call([&](auto const& p) { p.SetDockPosition(automation::DockPosition(position)); });
        }

        HRESULT STDMETHODCALLTYPE get_DockPosition(::DockPosition* result) noexcept final
        {
            return read(result, &Provider::DockPosition);
        }
    };

    struct TablePattern : PatternAdapter<TablePattern, ::ITableProvider, patterns::ITableProvider, Pattern::Table>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetRowHeaders(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetRowHeaders);
        }

        HRESULT STDMETHODCALLTYPE GetColumnHeaders(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetColumnHeaders);
        }

        HRESULT STDMETHODCALLTYPE get_RowOrColumnMajor(::RowOrColumnMajor* result) noexcept final
        {
            return read(result, &Provider::RowOrColumnMajor);
        }
    };

    struct TableItemPattern : PatternAdapter<TableItemPattern, ::ITableItemProvider, patterns::ITableItemProvider, Pattern::TableItem>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetRowHeaderItems(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetRowHeaderItems);
        }

        HRESULT STDMETHODCALLTYPE GetColumnHeaderItems(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetColumnHeaderItems);
        }
    };

    struct TogglePattern : PatternAdapter<TogglePattern, ::IToggleProvider, patterns::IToggleProvider, Pattern::Toggle>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Toggle() noexcept final
        {
            return call([](auto const& p) { p.Toggle(); });
        }

        HRESULT STDMETHODCALLTYPE get_ToggleState(::ToggleState* result) noexcept final
        {
            return read(result, &Provider::ToggleState);
        }
    };

    template<class Native, class Projected, Pattern Kind>
    struct TransformAdapter : PatternAdapter<TransformAdapter<Native, Projected, Kind>, Native, Projected, Kind>
    {
        using Adapter = PatternAdapter<TransformAdapter, Native, Projected, Kind>;
        using Extended = std::conditional_t<std::is_same_v<Native, ::ITransformProvider>,
            TransformAdapter<::ITransformProvider2, patterns::ITransformProvider2, Kind>, void>;
        using Adapter::Adapter;
        using Adapter::call;
        using Adapter::read;

        void* find_interface(guid const& id) const noexcept override
        {
            // ITransformProvider2 inherits the COM vtable of ITransformProvider.
            if (is_guid_of<::ITransformProvider>(id)) return Adapter::find_interface(guid_of<Native>());
            return Adapter::find_interface(id);
        }

        HRESULT STDMETHODCALLTYPE Move(double x, double y) noexcept
        {
            return call([&](auto const& p) { p.Move(x, y); });
        }

        HRESULT STDMETHODCALLTYPE Resize(double width, double height) noexcept
        {
            return call([&](auto const& p) { p.Resize(width, height); });
        }

        HRESULT STDMETHODCALLTYPE Rotate(double degrees) noexcept
        {
            return call([&](auto const& p) { p.Rotate(degrees); });
        }

        HRESULT STDMETHODCALLTYPE get_CanMove(BOOL* result) noexcept
        {
            return read(result, [](auto const& p) { return p.CanMove(); });
        }

        HRESULT STDMETHODCALLTYPE get_CanResize(BOOL* result) noexcept
        {
            return read(result, [](auto const& p) { return p.CanResize(); });
        }

        HRESULT STDMETHODCALLTYPE get_CanRotate(BOOL* result) noexcept
        {
            return read(result, [](auto const& p) { return p.CanRotate(); });
        }

        HRESULT STDMETHODCALLTYPE Zoom(double zoom) noexcept
        {
            return call([&](auto const& p) { p.Zoom(zoom); });
        }

        HRESULT STDMETHODCALLTYPE get_CanZoom(BOOL* result) noexcept
        {
            return read(result, &patterns::ITransformProvider2::CanZoom);
        }

        HRESULT STDMETHODCALLTYPE get_ZoomLevel(double* result) noexcept
        {
            return read(result, &patterns::ITransformProvider2::ZoomLevel);
        }

        HRESULT STDMETHODCALLTYPE get_ZoomMinimum(double* result) noexcept
        {
            return read(result, &patterns::ITransformProvider2::MinZoom);
        }

        HRESULT STDMETHODCALLTYPE get_ZoomMaximum(double* result) noexcept
        {
            return read(result, &patterns::ITransformProvider2::MaxZoom);
        }

        HRESULT STDMETHODCALLTYPE ZoomByUnit(::ZoomUnit unit) noexcept
        {
            return call([&](auto const& p) { p.ZoomByUnit(automation::ZoomUnit(unit)); });
        }
    };

    using TransformPattern = TransformAdapter<::ITransformProvider, patterns::ITransformProvider, Pattern::Transform>;
    using Transform2Pattern = TransformAdapter<::ITransformProvider2, patterns::ITransformProvider2, Pattern::Transform2>;

    struct ItemContainerPattern : PatternAdapter<ItemContainerPattern, ::IItemContainerProvider, patterns::IItemContainerProvider, Pattern::ItemContainer>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE FindItemByProperty(::IRawElementProviderSimple* start, PROPERTYID id,
            VARIANT match, ::IRawElementProviderSimple** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return apply([&](AutomationConnection& live, Provider const& p)
            {
                Raw after = start ? projected_element(start) : nullptr;
                auto key = property_for(id);
                auto found = p.FindItemByProperty(after, key, id ? projected_value(match) : nullptr);
                *result = live.provider(found).detach();
            });
        }
    };

    struct VirtualizedItemPattern : PatternAdapter<VirtualizedItemPattern, ::IVirtualizedItemProvider, patterns::IVirtualizedItemProvider, Pattern::VirtualizedItem>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Realize() noexcept final
        {
            return call([](auto const& p) { p.Realize(); });
        }
    };

    struct AnnotationPattern : PatternAdapter<AnnotationPattern, ::IAnnotationProvider, patterns::IAnnotationProvider, Pattern::Annotation>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_AnnotationTypeId(int* result) noexcept final
        {
            return read(result, &Provider::AnnotationTypeId);
        }

        HRESULT STDMETHODCALLTYPE get_AnnotationTypeName(BSTR* result) noexcept final
        {
            return read(result, &Provider::AnnotationTypeName);
        }

        HRESULT STDMETHODCALLTYPE get_Author(BSTR* result) noexcept final
        {
            return read(result, &Provider::Author);
        }

        HRESULT STDMETHODCALLTYPE get_DateTime(BSTR* result) noexcept final
        {
            return read(result, &Provider::DateTime);
        }

        HRESULT STDMETHODCALLTYPE get_Target(::IRawElementProviderSimple** result) noexcept final
        {
            return read(result, &Provider::Target);
        }
    };

    struct DragPattern : PatternAdapter<DragPattern, ::IDragProvider, patterns::IDragProvider, Pattern::Drag>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_IsGrabbed(BOOL* result) noexcept final
        {
            return read(result, &Provider::IsGrabbed);
        }

        HRESULT STDMETHODCALLTYPE get_DropEffect(BSTR* result) noexcept final
        {
            return read(result, &Provider::DropEffect);
        }

        HRESULT STDMETHODCALLTYPE get_DropEffects(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::DropEffects);
        }

        HRESULT STDMETHODCALLTYPE GetGrabbedItems(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetGrabbedItems);
        }
    };

    struct DropTargetPattern : PatternAdapter<DropTargetPattern, ::IDropTargetProvider, patterns::IDropTargetProvider, Pattern::DropTarget>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_DropTargetEffect(BSTR* result) noexcept final
        {
            return read(result, &Provider::DropEffect);
        }

        HRESULT STDMETHODCALLTYPE get_DropTargetEffects(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::DropEffects);
        }
    };

    struct ObjectModelPattern : PatternAdapter<ObjectModelPattern, ::IObjectModelProvider, patterns::IObjectModelProvider, Pattern::ObjectModel>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetUnderlyingObjectModel(::IUnknown** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return call([&](Provider const& p)
            {
                if (auto model = p.GetUnderlyingObjectModel()) *result = model.as<::IUnknown>().detach();
            });
        }
    };

    struct SpreadsheetPattern : PatternAdapter<SpreadsheetPattern, ::ISpreadsheetProvider, patterns::ISpreadsheetProvider, Pattern::Spreadsheet>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE GetItemByName(LPCWSTR name, ::IRawElementProviderSimple** result) noexcept final
        {
            if (!name) return E_INVALIDARG;
            return read(result, [=](auto const& p) { return p.GetItemByName(hstring(name)); });
        }
    };

    struct SpreadsheetItemPattern : PatternAdapter<SpreadsheetItemPattern, ::ISpreadsheetItemProvider, patterns::ISpreadsheetItemProvider, Pattern::SpreadsheetItem>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_Formula(BSTR* result) noexcept final
        {
            return read(result, &Provider::Formula);
        }

        HRESULT STDMETHODCALLTYPE GetAnnotationObjects(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetAnnotationObjects);
        }

        HRESULT STDMETHODCALLTYPE GetAnnotationTypes(SAFEARRAY** result) noexcept final
        {
            return read(result, &Provider::GetAnnotationTypes);
        }
    };

    struct StylesPattern : PatternAdapter<StylesPattern, ::IStylesProvider, patterns::IStylesProvider, Pattern::Styles>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_StyleId(int* result) noexcept final
        {
            return read(result, &Provider::StyleId);
        }

        HRESULT STDMETHODCALLTYPE get_StyleName(BSTR* result) noexcept final
        {
            return read(result, &Provider::StyleName);
        }

        HRESULT STDMETHODCALLTYPE get_FillColor(int* result) noexcept final
        {
            return read(result, &Provider::FillColor);
        }

        HRESULT STDMETHODCALLTYPE get_FillPatternStyle(BSTR* result) noexcept final
        {
            return read(result, &Provider::FillPatternStyle);
        }

        HRESULT STDMETHODCALLTYPE get_Shape(BSTR* result) noexcept final
        {
            return read(result, &Provider::Shape);
        }

        HRESULT STDMETHODCALLTYPE get_FillPatternColor(int* result) noexcept final
        {
            return read(result, &Provider::FillPatternColor);
        }

        HRESULT STDMETHODCALLTYPE get_ExtendedProperties(BSTR* result) noexcept final
        {
            return read(result, &Provider::ExtendedProperties);
        }
    };

    struct SynchronizedInputPattern : PatternAdapter<SynchronizedInputPattern, ::ISynchronizedInputProvider, patterns::ISynchronizedInputProvider, Pattern::SynchronizedInput>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE StartListening(::SynchronizedInputType type) noexcept final
        {
            return call([&](auto const& p) { p.StartListening(automation::SynchronizedInputType(type)); });
        }

        HRESULT STDMETHODCALLTYPE Cancel() noexcept final
        {
            return call([](auto const& p) { p.Cancel(); });
        }
    };

    struct CustomNavigationPattern : PatternAdapter<CustomNavigationPattern, ::ICustomNavigationProvider, patterns::ICustomNavigationProvider, Pattern::CustomNavigation>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE Navigate(::NavigateDirection direction, ::IRawElementProviderSimple** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return apply([&](AutomationConnection& live, Provider const& p)
            {
                auto next = p.NavigateCustom(peers::AutomationNavigationDirection(direction));
                *result = native_element(live, next).detach();
            });
        }
    };
}

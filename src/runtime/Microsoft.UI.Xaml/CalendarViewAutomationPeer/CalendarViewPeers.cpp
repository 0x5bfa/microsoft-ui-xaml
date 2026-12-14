// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarViewDayItem/CalendarViewDayItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ViewImpl = Controls::implementation::CalendarView;
    using DayImpl = Controls::implementation::CalendarViewDayItem;
    using View = Controls::CalendarView;
    using Day = Controls::CalendarViewDayItem;
    using FrameworkPeer = FrameworkElementAutomationPeer;

    // These are internal peers. The public contract has no CalendarView peer
    // factories, but the returned AutomationPeer must expose UIA providers.
    struct CalendarViewHeaderAutomationPeer : FrameworkPeer
    {
        CalendarViewHeaderAutomationPeer(View const& view, hstring const& text) : FrameworkPeer(view), name(text) {}
        Type GetAutomationControlTypeCore() override { return Type::HeaderItem; }
        hstring GetClassNameCore() override { return L"CalendarViewHeader"; }
        hstring GetNameCore() override { return name; }

    private:
        hstring name;
    };

    struct CalendarScrollViewerAutomationPeer : implements<CalendarScrollViewerAutomationPeer,
        Automation::Provider::IScrollProvider, FrameworkPeer, no_module_lock>
    {
        CalendarScrollViewerAutomationPeer(Controls::ScrollViewer const& value, View const& view) : calendar(view)
        {
            owner = value;
        }

        Type GetAutomationControlTypeCore() override { return Type::Pane; }
        hstring GetClassNameCore() override { return L"CalendarScrollViewer"; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Scroll) return get_strong().as<Automation::Provider::IScrollProvider>();
            return FrameworkPeer::GetPatternCore(pattern);
        }
        collections::IVector<Peer> GetChildrenCore() override
        {
            auto result = single_threaded_vector<Peer>();
            if (auto parent = calendar.get())
            {
                auto data = get_self<ViewImpl>(parent);
                if (data->active_viewer() == Owner())
                    for (auto const& cell : data->cells)
                        if (auto item = cell.control.get()) result.Append(CreatePeerForElement(item));
            }
            return result;
        }
        Controls::ScrollViewer viewer()
        {
            auto control = Owner().try_as<Controls::ScrollViewer>();
            if (!control) throw hresult_error(HRESULT(0x80040201));
            return control;
        }
        bool HorizontallyScrollable() { return false; }
        double HorizontalScrollPercent() { return -1; }
        double HorizontalViewSize() { return 100; }
        bool VerticallyScrollable() { return viewer().ScrollableHeight() > 0; }
        double VerticalScrollPercent()
        {
            auto control = viewer();
            return control.ScrollableHeight() ? control.VerticalOffset() * 100 / control.ScrollableHeight() : -1;
        }
        double VerticalViewSize()
        {
            auto control = viewer();
            return control.ExtentHeight() ? 100 * control.ViewportHeight() / control.ExtentHeight() : 100;
        }
        void Scroll(Automation::ScrollAmount horizontal, Automation::ScrollAmount vertical)
        {
            using Amount = Automation::ScrollAmount;
            if (horizontal != Amount::NoAmount) throw hresult_invalid_argument();
            if (vertical == Amount::NoAmount) return;
            auto parent = calendar.get();
            if (!parent || !parent.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            auto control = viewer();
            if (!control.ScrollableHeight()) throw hresult_illegal_method_call();
            double delta = control.ViewportHeight();
            switch (vertical)
            {
            case Amount::SmallIncrement:
            case Amount::SmallDecrement:
                delta /= get_self<ViewImpl>(parent)->rows;
                break;
            case Amount::LargeIncrement:
            case Amount::LargeDecrement:
                break;
            default: throw hresult_invalid_argument();
            }
            if (vertical == Amount::SmallDecrement || vertical == Amount::LargeDecrement) delta = -delta;
            control.ChangeView(nullptr, control.VerticalOffset() + delta, nullptr, true);
        }
        void SetScrollPercent(double horizontal, double vertical)
        {
            if (horizontal != -1) throw hresult_invalid_argument();
            if (vertical == -1) return;
            if (!std::isfinite(vertical) || vertical < 0 || vertical > 100) throw hresult_invalid_argument();
            auto parent = calendar.get();
            if (!parent || !parent.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            auto control = viewer();
            if (!control.ScrollableHeight()) throw hresult_illegal_method_call();
            control.ChangeView(nullptr, control.ScrollableHeight() * vertical / 100, nullptr, true);
        }

    private:
        weak_ref<View> calendar;
    };

    struct CalendarViewAutomationPeer : implements<CalendarViewAutomationPeer,
        Automation::Provider::IGridProvider, Automation::Provider::ITableProvider, Automation::Provider::ISelectionProvider,
        Automation::Provider::IValueProvider, FrameworkPeer, no_module_lock>
    {
        explicit CalendarViewAutomationPeer(View const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Calendar; }
        hstring GetClassNameCore() override { return L"CalendarView"; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            if (kind == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
            if (kind == Pattern::Grid) return get_strong().as<Automation::Provider::IGridProvider>();
            if (kind == Pattern::Table) return get_strong().as<Automation::Provider::ITableProvider>();
            return FrameworkPeer::GetPatternCore(kind);
        }

        View view()
        {
            auto control = Owner().try_as<View>();
            if (!control) throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
            return control;
        }
        collections::IVector<Peer> GetChildrenCore() override
        {
            auto calendar = view();
            auto data = get_self<ViewImpl>(calendar);
            auto result = single_threaded_vector<Peer>();
            auto append = [&](Xaml::UIElement const& child)
            {
                if (child && child.Visibility() == Xaml::Visibility::Visible)
                    if (auto peer = CreatePeerForElement(child)) result.Append(peer);
            };
            for (auto& button : data->buttons) append(button.get());
            if (calendar.DisplayMode() == ViewImpl::Mode::Month)
                for (auto& title : data->weekdays) append(title.get());
            if (auto scroll = data->active_viewer()) append(scroll);
            else for (auto& cell : data->cells) append(cell.control.get());
            return result;
        }
        bool CanSelectMultiple() { return view().SelectionMode() == Controls::CalendarViewSelectionMode::Multiple; }
        bool IsSelectionRequired() { return false; }
        bool IsReadOnly() { return true; }
        hstring Value()
        {
            auto control = view();
            auto selection = control.SelectedDates();
            return selection.Size() == 1 ? get_self<ViewImpl>(control)->formatted(selection.GetAt(0), L"day month.full year") :
                control.TemplateSettings().HeaderText();
        }
        void SetValue(hstring const&)
        {
            // The calendar reports a date or scope label, not an editable string.
            // Match the original read-only IValueProvider rejection code.
            throw hresult_error(E_NOTIMPL, L"CalendarView exposes a read-only automation value.");
        }
        Automation::RowOrColumnMajor RowOrColumnMajor() { return Automation::RowOrColumnMajor::RowMajor; }
        int32_t ColumnCount() { return get_self<ViewImpl>(view())->columns; }
        int32_t RowCount()
        {
            auto control = view();
            auto data = get_self<ViewImpl>(control);
            if (data->cells.empty()) return data->rows;
            return std::max(data->rows, 1 + data->cells.back().slot / data->columns);
        }
        Provider GetItem(int32_t row, int32_t column)
        {
            auto control = view();
            auto data = get_self<ViewImpl>(control);
            if (row < 0 || column < 0 || row >= RowCount() || column >= data->columns) throw hresult_invalid_argument();
            for (auto& cell : data->cells)
                if (cell.slot == row * data->columns + column)
                    if (auto item = cell.control.get()) return ProviderFromPeer(CreatePeerForElement(item));
            return nullptr;
        }
        com_array<Provider> GetSelection()
        {
            auto control = view();
            auto data = get_self<ViewImpl>(control);
            std::vector<Provider> result;
            if (control.DisplayMode() == ViewImpl::Mode::Month)
                for (auto& cell : data->cells)
                    if (auto child = cell.control.get(); child && data->selected(cell.date))
                        result.push_back(ProviderFromPeer(CreatePeerForElement(child)));
            return com_array<Provider>(result.begin(), result.end());
        }
        com_array<Provider> GetColumnHeaders()
        {
            auto control = view();
            std::vector<Provider> result;
            if (control.DisplayMode() == ViewImpl::Mode::Month)
                for (auto& label : get_self<ViewImpl>(control)->weekdays)
                    if (auto child = label.get()) result.push_back(ProviderFromPeer(CreatePeerForElement(child)));
            return com_array<Provider>(result.begin(), result.end());
        }
        com_array<Provider> GetRowHeaders() { return {}; }
    };

    template<class D, class Action>
    struct CalendarViewBaseItemAutomationPeer : implements<D, Action, Automation::Provider::IGridItemProvider,
        Automation::Provider::ITableItemProvider, Automation::Provider::IScrollItemProvider, FrameworkPeer, no_module_lock>
    {
        using Object = mux::runtime::Object;
        using Provider = Automation::Provider::IRawElementProviderSimple;
        using Pattern = Peers::PatternInterface;
        weak_ref<View> calendar;
        View view()
        {
            auto item = this->Owner().template try_as<Day>();
            auto result = item ? get_self<DayImpl>(item)->calendar.get() : calendar.get();
            if (!result) throw hresult_error(HRESULT(0x80040201));
            return result;
        }
        ViewImpl::Cell cell()
        {
            auto parent = view();
            for (auto const& entry : get_self<ViewImpl>(parent)->cells)
                if (entry.control.get() == this->Owner()) return entry;
            throw hresult_error(HRESULT(0x80040201));
        }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::GridItem) return this->get_strong().template as<Automation::Provider::IGridItemProvider>();
            if (kind == Pattern::TableItem) return this->get_strong().template as<Automation::Provider::ITableItemProvider>();
            if (kind == Pattern::ScrollItem) return this->get_strong().template as<Automation::Provider::IScrollItemProvider>();
            constexpr bool day = std::is_same_v<Action, Automation::Provider::ISelectionItemProvider>;
            if (kind == (day ? Pattern::SelectionItem : Pattern::Invoke)) return this->get_strong().template as<Action>();
            return FrameworkPeer::GetPatternCore(kind);
        }
        int32_t Row() { return cell().slot / get_self<ViewImpl>(view())->columns; }
        int32_t Column() { return cell().slot % get_self<ViewImpl>(view())->columns; }
        int32_t RowSpan() { return 1; }
        int32_t ColumnSpan() { return 1; }
        Provider ContainingGrid() { return this->ProviderFromPeer(FrameworkPeer::CreatePeerForElement(view())); }
        void ScrollIntoView()
        {
            auto parent = view();
            auto data = get_self<ViewImpl>(parent);
            auto item = cell();
            if (auto scroll = data->active_viewer(); scroll && scroll.ViewportHeight() > 0)
            {
                double size = scroll.ViewportHeight() / data->rows;
                auto position = scroll.VerticalOffset() / size;
                double row = std::floor(position) + item.slot / data->columns;
                if (row < position) scroll.ChangeView(nullptr, row * size, nullptr, true);
                else if (row + 1 > position + data->rows)
                    scroll.ChangeView(nullptr, (row + 1 - data->rows) * size, nullptr, true);
            }
            else parent.SetDisplayDate(item.date);
        }
        com_array<Provider> GetRowHeaderItems()
        {
            auto parent = view();
            if (auto header = get_self<ViewImpl>(parent)->row_header(cell().date))
                return { this->ProviderFromPeer(header) };
            return {};
        }
        com_array<Provider> GetColumnHeaderItems()
        {
            auto parent = view();
            if (parent.DisplayMode() == ViewImpl::Mode::Month)
                if (auto label = get_self<ViewImpl>(parent)->weekdays[Column()].get())
                    return { this->ProviderFromPeer(FrameworkPeer::CreatePeerForElement(label)) };
            return {};
        }
    };

    struct CalendarViewDayItemAutomationPeer : CalendarViewBaseItemAutomationPeer<CalendarViewDayItemAutomationPeer,
        Automation::Provider::ISelectionItemProvider>
    {
        explicit CalendarViewDayItemAutomationPeer(Day const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::DataItem; }
        hstring GetClassNameCore() override { return L"CalendarViewDayItem"; }
        hstring GetNameCore() override
        {
            auto name = FrameworkPeer::GetNameCore();
            auto item = Owner().try_as<Day>();
            if (item && get_self<DayImpl>(item)->today)
                return name + mux::runtime::localized_string(5106, L", today");
            return name;
        }
        bool IsEnabledCore() override
        {
            auto item = Owner().try_as<Day>();
            if (!item || !item.IsEnabled() || item.IsBlackout()) return false;
            auto parent = get_self<DayImpl>(item)->calendar.get();
            return !parent || parent.IsEnabled();
        }
        bool IsSelected() { return get_self<ViewImpl>(view())->selected(cell().date); }
        Provider SelectionContainer() { return ContainingGrid(); }
        void Select()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            view().SelectedDates().ReplaceAll({ cell().date });
        }
        void AddToSelection()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            if (!IsSelected()) view().SelectedDates().Append(cell().date);
        }
        void RemoveFromSelection()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<ViewImpl>(view())->blackout(cell().date);
        }
    };

    struct CalendarViewItemAutomationPeer : CalendarViewBaseItemAutomationPeer<CalendarViewItemAutomationPeer,
        Automation::Provider::IInvokeProvider>
    {
        CalendarViewItemAutomationPeer(Xaml::FrameworkElement const& value, View const& parent)
        {
            owner = value;
            calendar = parent;
        }
        Type GetAutomationControlTypeCore() override { return Type::Button; }
        hstring GetClassNameCore() override { return L"CalendarViewItem"; }
        void Invoke()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<ViewImpl>(view())->activate(cell().date, Xaml::FocusState::Programmatic);
        }
    };
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CalendarView::Peer CalendarView::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::CalendarViewAutomationPeer>(self().as<Controls::CalendarView>()).as<Peer>();
    }

    CalendarViewDayItem::Peer CalendarViewDayItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::CalendarViewDayItemAutomationPeer>(self().as<Controls::CalendarViewDayItem>()).as<Peer>();
    }

    void CalendarView::install_item_peer(Xaml::FrameworkElement const& element, bool header)
    {
        using namespace Automation::Peers::implementation;
        if (header)
            node(element).peer.set(make_self<FrameworkElementAutomationPeer>(element).as<Peer>());
        else
            node(element).peer.set(make_self<CalendarViewItemAutomationPeer>(element, self().as<Controls::CalendarView>()).as<Peer>());
    }

    CalendarView::Peer CalendarView::row_header(Date date)
    {
        if (DisplayMode() == Mode::Decade) return nullptr;
        auto name = formatted(date, DisplayMode() == Mode::Month ? L"month.full year" : L"year");
        // The same month/year should have one provider even across adjacent rows.
        if (auto current = currentHeader.get(); current && current.GetName() == name) return current;
        if (auto previous = previousHeader.get(); previous && previous.GetName() == name) return previous;
        auto header = make_self<Automation::Peers::implementation::CalendarViewHeaderAutomationPeer>(
            self().as<Controls::CalendarView>(), name).as<Peer>();
        previousHeader.set(currentHeader.get());
        currentHeader.set(header);
        return header;
    }

    void CalendarView::install_scroll_peer(Controls::ScrollViewer const& viewer)
    {
        node(viewer).peer.set(make_self<Automation::Peers::implementation::CalendarScrollViewerAutomationPeer>(
            viewer, self().as<Controls::CalendarView>()).as<Peer>());
    }

    void CalendarView::selection_automation(Dates const& added, Dates const& removed)
    {
        using Event = Automation::Peers::AutomationEvents;
        using PeerFactory = Automation::Peers::FrameworkElementAutomationPeer;
        if (!peer.get() && !Peer::ListenerExists(Event::SelectionPatternOnInvalidated) &&
            !Peer::ListenerExists(Event::SelectionItemPatternOnElementSelected) &&
            !Peer::ListenerExists(Event::SelectionItemPatternOnElementAddedToSelection) &&
            !Peer::ListenerExists(Event::SelectionItemPatternOnElementRemovedFromSelection)) return;
        bool single = added.size() == 1 && SelectedDates().Size() == 1;
        if (!single && added.size() + removed.size() > 20)
        {
            PeerFactory::CreatePeerForElement(self()).RaiseAutomationEvent(Event::SelectionPatternOnInvalidated);
            return;
        }
        for (auto date : added)
            if (auto item = day_item(date)) PeerFactory::CreatePeerForElement(item).RaiseAutomationEvent(single ?
                Event::SelectionItemPatternOnElementSelected : Event::SelectionItemPatternOnElementAddedToSelection);
        for (auto date : removed)
            if (auto item = day_item(date))
                PeerFactory::CreatePeerForElement(item).RaiseAutomationEvent(Event::SelectionItemPatternOnElementRemovedFromSelection);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/CalendarView/CalendarView.mux.h"
#include "controls/CalendarViewDayItem/CalendarViewDayItem.mux.h"
#include "runtime/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ViewImpl = Controls::implementation::CalendarView;
    using DayImpl = Controls::implementation::CalendarViewDayItem;
    using View = Controls::CalendarView;
    using Day = Controls::CalendarViewDayItem;
    using FrameworkPeer = FrameworkElementAutomationPeer;

    // These are internal peers. The public contract has no CalendarView peer
    // factories, but the returned AutomationPeer must expose UIA providers.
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
            for (auto& cell : data->cells) append(cell.control.get());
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
        void SetValue(hstring const&) { throw hresult_error(HRESULT(0x80131509)); } // Read-only value
        Automation::RowOrColumnMajor RowOrColumnMajor() { return Automation::RowOrColumnMajor::RowMajor; }
        int32_t ColumnCount() { return get_self<ViewImpl>(view())->columns; }
        int32_t RowCount() { return get_self<ViewImpl>(view())->rows; }
        Provider GetItem(int32_t row, int32_t column)
        {
            auto control = view();
            auto data = get_self<ViewImpl>(control);
            if (row < 0 || column < 0 || row >= data->rows || column >= data->columns) throw hresult_invalid_argument();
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
        void ScrollIntoView() { view().SetDisplayDate(cell().date); }
        com_array<Provider> GetRowHeaderItems() { return {}; }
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

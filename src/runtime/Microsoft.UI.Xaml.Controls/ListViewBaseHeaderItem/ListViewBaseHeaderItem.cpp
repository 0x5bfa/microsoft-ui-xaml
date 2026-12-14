// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBaseHeaderItem/ListViewBaseHeaderItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewBaseHeaderItemAutomationPeer/ListViewBaseHeaderItemAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool ListViewBaseHeaderItem::can_invoke()
    {
        auto view = Controls::ItemsControl::GetItemsOwner(self()).try_as<Controls::ListViewBase>();
        auto zoom = view ? view.SemanticZoomOwner() : nullptr;
        return zoom && zoom.CanChangeViews() && view.IsZoomedInView();
    }

    void ListViewBaseHeaderItem::invoke()
    {
        if (!IsEnabled() || !can_invoke()) return;
        auto view = Controls::ItemsControl::GetItemsOwner(self()).as<Controls::ListViewBase>();
        Focus(Xaml::FocusState::Programmatic);
        view.SemanticZoomOwner().IsZoomedInViewActive(false);
    }

    void ListViewBaseHeaderItem::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (can_invoke() && IsEnabled() && e.GetCurrentPoint(self()).Properties().IsLeftButtonPressed())
        {
            pressed = true;
            e.Handled(true);
            update_state(true);
        }
    }

    void ListViewBaseHeaderItem::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (!std::exchange(pressed, false)) return;
        update_state(true);
        e.Handled(true);
        invoke();
    }

    void ListViewBaseHeaderItem::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        using mux::runtime::Key;
        if (!IsEnabled() || e.Handled()) return;
        if (e.Key() == Key::Enter || e.Key() == Key::Space || e.Key() == Key::GamepadA)
        {
            if (!can_invoke()) return;
            pressed = true;
            update_state(true);
            e.Handled(true);
        }
        else if (e.Key() == Key::Down || e.Key() == Key::Up)
        {
            auto view = Controls::ItemsControl::GetItemsOwner(self());
            if (!view) return;
            for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
                if (view.GroupHeaderContainerFromItemContainer(view.ContainerFromIndex(i)) == self())
                {
                    auto row = view.ContainerFromIndex(e.Key() == Key::Down ? i : i - 1).try_as<Visual>();
                    if (row) e.Handled(row.Focus(Xaml::FocusState::Keyboard));
                    break;
                }
        }
    }

    void ListViewBaseHeaderItem::OnKeyUp(Input::KeyRoutedEventArgs const& e)
    {
        using mux::runtime::Key;
        if (pressed && (e.Key() == Key::Space || e.Key() == Key::Enter || e.Key() == Key::GamepadA))
        {
            pressed = false;
            update_state(true);
            e.Handled(true);
            invoke();
        }
    }

    void ListViewBaseHeaderItem::update_state(bool transitions)
    {
        if (!Template()) return;
        auto control = self().as<Controls::Control>();
        Xaml::VisualStateManager::GoToState(control,
            !IsEnabled() ? L"Disabled" : pressed ? L"Pressed" : over ? L"PointerOver" : L"Normal", transitions);
        Xaml::VisualStateManager::GoToState(control, FocusState() == Xaml::FocusState::Unfocused ? L"Unfocused" :
            FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused", transitions);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using HeaderItem = Controls::implementation::ListViewBaseHeaderItem;
    struct HeaderInvokeProvider : implements<HeaderInvokeProvider, Automation::Provider::IInvokeProvider>
    {
        explicit HeaderInvokeProvider(Controls::ListViewBaseHeaderItem const& value) : header(value) {}
        void Invoke()
        {
            auto target = header.get();
            if (!target) throw hresult_error(HRESULT(0x80040201));
            if (!target.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<HeaderItem>(target)->invoke();
        }
        weak_ref<Controls::ListViewBaseHeaderItem> header;
    };

    AutomationPeer::Object ListViewBaseHeaderItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto header = Owner().try_as<Controls::ListViewBaseHeaderItem>();
        if (pattern == Pattern::Invoke && header && get_self<HeaderItem>(header)->can_invoke())
            return make<HeaderInvokeProvider>(header);
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    int32_t ListViewBaseHeaderItemAutomationPeer::GetPositionInSetCore()
    {
        auto header = Owner().try_as<Controls::ListViewBaseHeaderItem>();
        return header ? get_self<HeaderItem>(header)->groupIndex + 1 : 0;
    }

    int32_t ListViewBaseHeaderItemAutomationPeer::GetSizeOfSetCore()
    {
        auto list = Controls::ItemsControl::GetItemsOwner(Owner());
        auto view = list ? list.ItemsSource().try_as<Data::ICollectionView>() : nullptr;
        return view && view.CollectionGroups() ? int32_t(view.CollectionGroups().Size()) : 0;
    }

    collections::IVector<AutomationPeer::Peer> ListViewBaseHeaderItemAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        auto header = Owner();
        auto list = Controls::ItemsControl::GetItemsOwner(header);
        if (!list) return result;
        auto parent = CreatePeerForElement(list).try_as<Peers::ItemsControlAutomationPeer>();
        if (parent)
            for (int32_t i = 0; i < int32_t(list.Items().Size()); ++i)
            {
                auto row = list.ContainerFromIndex(i);
                if (row && list.GroupHeaderContainerFromItemContainer(row) == header)
                    if (auto peer = parent.CreateItemAutomationPeer(list.Items().GetAt(i))) result.Append(peer);
            }
        return result;
    }

    AutomationPeer::Rect ListViewBaseHeaderItemAutomationPeer::GetBoundingRectangleCore()
    {
        auto bounds = FrameworkElementAutomationPeer::GetBoundingRectangleCore();
        for (auto const& child : GetChildrenCore())
        {
            auto r = child.GetBoundingRectangle();
            if (!r.Width || !r.Height) continue;
            auto right = std::max(bounds.X + bounds.Width, r.X + r.Width);
            auto bottom = std::max(bounds.Y + bounds.Height, r.Y + r.Height);
            bounds.X = std::min(bounds.X, r.X);
            bounds.Y = std::min(bounds.Y, r.Y);
            bounds.Width = right - bounds.X;
            bounds.Height = bottom - bounds.Y;
        }
        return bounds;
    }
}

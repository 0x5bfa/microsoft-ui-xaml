// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SELECTORINPUT)
    void SelectorItem::attach(Primitives::Selector const& value)
    {
        selector = value;
        pointerOver = pressed = false;
    }

    void SelectorItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        ContentControl::replaced(key, old, next);
        if (&key == &IsSelectedDescriptor)
        {
            if (auto parent = selector.get())
            {
                auto index = parent.IndexFromContainer(self());
                get_self<Selector>(parent)->set_selected(index, IsSelected());
                using namespace Automation::Peers;
                if (index >= 0 && AutomationPeer::ListenerExists(AutomationEvents::PropertyChanged))
                {
                    auto owner = FrameworkElementAutomationPeer::CreatePeerForElement(parent).try_as<ItemsControlAutomationPeer>();
                    if (owner)
                        if (auto item = owner.CreateItemAutomationPeer(parent.ItemFromContainer(self())))
                            item.RaisePropertyChangedEvent(make<Automation::implementation::AutomationProperty>(30079), old, next);
                }
            }
        }
        if (&key == &IsSelectedDescriptor || &key == &IsEnabledDescriptor || &key == &FocusStateDescriptor ||
            &key == &ActualThemeDescriptor)
            update_state(true);
    }

    SelectorItem::Visual SelectorItem::default_content()
    {
        auto combo = self().try_as<Controls::ComboBoxItem>();
        if (combo || self().try_as<Controls::ListBoxItem>())
        {
            auto padding = resource(combo ? L"ComboBoxItemThemePadding" : L"ListBoxItemPadding");
            auto fallback = combo ? Xaml::Thickness{ 11, 5, 11, 7 } : Xaml::Thickness{ 12, 9, 12, 12 };
            update(PaddingDescriptor, Source::Inherited, padding.value_or(box_value(fallback)));
        }
        return ContentControl::default_content();
    }

    void SelectorItem::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        ContentControl::paint(surface, bounds, opacity);
        if (!Template())
            if (auto brush = stateBrush.get())
                surface.box(bounds, brush, nullptr, {}, opacity, CornerRadius(), BackgroundSizing());
    }

    void SelectorItem::update_state(bool transitions)
    {
        auto parent = selector.get();
        // IsSelected changes before the selection transaction publishes its new indices.
        auto chosen = IsSelected();
        if (parent) chosen = get_self<Selector>(parent)->highlighted(parent.IndexFromContainer(self()), chosen);
        if (!Template())
        {
            auto combo = self().try_as<Controls::ComboBoxItem>();
            if (!combo && !self().try_as<Controls::ListBoxItem>()) return;
            Media::Brush brush{ nullptr };
            if (chosen || (IsEnabled() && (pressed || pointerOver)))
            {
                hstring key{ combo ? L"ComboBoxItemBackground" : L"ListBoxItemBackground" };
                if (chosen) key = key + L"Selected";
                if (!IsEnabled()) key = key + L"Disabled";
                else if (pressed) key = key + L"Pressed";
                else if (pointerOver) key = key + L"PointerOver";
                if (auto themed = resource(key)) brush = (*themed).try_as<Media::Brush>();
                if (!brush)
                {
                    using Color = winrt::Windows::UI::Color;
                    auto alpha = uint8_t(pressed ? 112 : pointerOver ? 80 : 56);
                    brush = Media::SolidColorBrush(chosen ? Color{ alpha, 0, 120, 215 } : Color{ alpha, 128, 128, 128 });
                }
            }
            if (stateBrush.get() != brush)
            {
                stateBrush.set(brush);
                InvalidateMeasure();
            }
            return;
        }
        stateBrush.set(nullptr);
        auto control = self().as<Controls::Control>();
        auto state = [&](wchar_t const* name) { Xaml::VisualStateManager::GoToState(control, name, transitions); };
        state(!IsEnabled() ? (Content().try_as<Controls::Control>() ? L"Normal" : L"Disabled") :
            pressed ? L"Pressed" : pointerOver ? L"PointerOver" : L"Normal");
        if (chosen)
            state(!IsEnabled() ? L"SelectedDisabled" : pressed ? L"SelectedPressed" :
                pointerOver ? L"SelectedPointerOver" : parent && Selector::GetIsSelectionActive(parent) ?
                L"Selected" : L"SelectedUnfocused");
        else state(L"Unselected");
        state(!IsEnabled() || FocusState() == Xaml::FocusState::Unfocused ? L"Unfocused" :
            FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused");
    }

    void SelectorItem::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        pointerOver = true;
        update_state(true);
    }

    void SelectorItem::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        pointerOver = pressed = false;
        update_state(true);
    }

    void SelectorItem::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (!IsEnabled() || !e.GetCurrentPoint(self()).Properties().IsLeftButtonPressed()) return;
        pressed = true;
        e.Handled(true);
        update_state(false);
    }

    void SelectorItem::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (!std::exchange(pressed, false)) return;
        update_state(true);
        if (auto parent = selector.get(); parent && parent.IsEnabled() && IsEnabled())
        {
            e.Handled(true);
            get_self<Selector>(parent)->activate(parent.IndexFromContainer(self()), true);
        }
    }

    void SelectorItem::OnPointerCaptureLost(Input::PointerRoutedEventArgs const&)
    {
        pressed = false;
        update_state(true);
    }
#else
#include "Controls.Primitives.SelectorItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void SelectorItem::OnPointerCanceled(Input::PointerRoutedEventArgs const& e) { OnPointerCaptureLost(e); }
}
#endif

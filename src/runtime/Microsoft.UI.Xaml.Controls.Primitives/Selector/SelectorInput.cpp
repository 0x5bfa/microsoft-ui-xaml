// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Selector/Selector.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/SelectorItem/SelectorItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation/AutomationProperty/AutomationProperty.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using mux::runtime::Key;

    void Selector::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        ItemsControl::PrepareContainerForItemOverride(container, item);
        if (auto row = container.try_as<Primitives::SelectorItem>())
        {
            auto target = get_self<SelectorItem>(row);
            target->attach(nullptr);
            auto index = IndexFromContainer(container);
            if (index >= 0 && row.IsSelected() != selected(index)) row.IsSelected(selected(index));
            target->attach(self().as<Primitives::Selector>());
            target->update_state(false);
        }
    }

    void Selector::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (auto row = container.try_as<Primitives::SelectorItem>()) get_self<SelectorItem>(row)->attach(nullptr);
        ItemsControl::ClearContainerForItemOverride(container, item);
    }

    bool Selector::GetIsSelectionActive(Xaml::DependencyObject const& element)
    {
        if (!element) throw hresult_invalid_argument();
        auto value = element.try_as<Primitives::Selector>();
        return value && get_self<Selector>(value)->active;
    }

    void Selector::refresh_containers()
    {
        for (auto const& slot : slots)
            if (slot)
                if (auto row = slot->container.get().try_as<Primitives::SelectorItem>())
                    get_self<SelectorItem>(row)->update_state(true);
    }

    void Selector::selection_active(bool value)
    {
        if (std::exchange(active, value) == value) return;
        update_state(true);
        refresh_containers();
    }

    void Selector::OnGotFocus(Xaml::RoutedEventArgs const& e)
    {
        auto index = IndexFromContainer(e.OriginalSource().try_as<Container>());
        if (index >= 0) focusedIndex = index;
        selection_active(true);
    }

    void Selector::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        if (auto surface = host())
            for (auto current = surface->focused.get(); current; current = node(current).visual_parent())
                if (current == self()) return;
        selection_active(false);
    }

    void Selector::activate(int32_t index, bool)
    {
        if (index >= 0 && selectable(index)) select_only(index);
    }

    bool Selector::selectable(int32_t index)
    {
        if (index < 0 || uint32_t(index) >= Items().Size()) return false;
        auto item = ContainerFromIndex(index).try_as<Controls::Control>();
        if (!item) item = Items().GetAt(index).try_as<Primitives::SelectorItem>();
        return !item || (item.IsEnabled() && item.Visibility() == Xaml::Visibility::Visible);
    }

    void Selector::selection_changed(int32_t, int32_t current)
    {
        if (current < 0) return;
        focusedIndex = current;
        scroll_to(current);
    }

    void Selector::focus_item(int32_t index, Xaml::FocusState state)
    {
        if (!selectable(index)) return;
        focusedIndex = index;
        scroll_to(index);
        if (auto target = ContainerFromIndex(index).try_as<Visual>()) target.Focus(state);
    }

    void Selector::scroll_to(int32_t index)
    {
        auto row = ContainerFromIndex(index).try_as<Visual>();
        if (!row) return;
        for (auto parent = node(row).visual_parent(); parent; parent = node(parent).visual_parent())
        {
            auto viewer = parent.try_as<Controls::ScrollViewer>();
            if (!viewer) continue;
            auto bounds = node(row).absolute();
            auto viewport = node(viewer).absolute();
            auto offset = [](double start, double size, double extent)
            {
                if (start < 0 || size > extent) return start;
                return std::max(0., start + size - extent);
            };
            auto x = offset(bounds.X - viewport.X, bounds.Width, viewer.ViewportWidth());
            auto y = offset(bounds.Y - viewport.Y, bounds.Height, viewer.ViewportHeight());
            if (x || y) viewer.ChangeView(viewer.HorizontalOffset() + x, viewer.VerticalOffset() + y, nullptr, true);
            break;
        }
    }

    int32_t Selector::navigate(Key key, int32_t current)
    {
        auto count = int32_t(Items().Size());
        if (!count) return -1;
        int32_t step = 1, target = current;
        switch (key)
        {
        case Key::Home: target = 0; break;
        case Key::End: target = count - 1; step = -1; break;
        case Key::GamepadLeftTrigger: case Key::GamepadLeftShoulder: case Key::PageUp:
        case Key::GamepadRightTrigger: case Key::GamepadRightShoulder: case Key::PageDown:
        {
            bool back = key == Key::PageUp || key == Key::GamepadLeftTrigger || key == Key::GamepadLeftShoulder;
            auto row = ContainerFromIndex(std::max(current, 0)).try_as<Visual>();
            float height = row ? row.RenderSize().Height : 0;
            float page = RenderSize().Height;
            if (row)
                for (auto ancestor = node(row).visual_parent(); ancestor; ancestor = node(ancestor).visual_parent())
                    if (auto viewer = ancestor.try_as<Controls::ScrollViewer>())
                    {
                        page = float(viewer.ViewportHeight());
                        break;
                    }
            step = back ? -1 : 1;
            target = std::clamp(current + step * (height > 0 ? std::max(1, int32_t(page / height) - 1) : 1), 0, count - 1);
            break;
        }
        case Key::Left: case Key::Right: case Key::Up: case Key::Down:
            if (key == Key::Up || (key != Key::Down && (key == Key::Left) !=
                (FlowDirection() == Xaml::FlowDirection::RightToLeft))) step = -1;
            target = current < 0 ? (step > 0 ? 0 : count - 1) : current + step;
            break;
        default: return -1;
        }
        while (target >= 0 && target < count)
        {
            if (selectable(target)) return target;
            target += step;
        }
        return -1;
    }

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
}

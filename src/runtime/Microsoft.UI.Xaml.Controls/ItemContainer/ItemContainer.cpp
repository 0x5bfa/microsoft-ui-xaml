// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemContainer/ItemContainer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemContainer/ItemContainerInvokedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ItemContainerAutomationPeer/ItemContainerAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        thread_local weak_ref<ItemContainer> mouseOwner;
    }

    ItemContainer::Visual ItemContainer::default_content()
    {
        Controls::Grid panel;
        panel.Name(L"PART_ContainerRoot");
        get_self<Xaml::implementation::FrameworkElement>(panel.as<Element>())->scopeRoot = true;
        auto group = [&](hstring const& name, std::initializer_list<wchar_t const*> values)
        {
            Xaml::VisualStateGroup states;
            get_self<Xaml::implementation::VisualStateGroup>(states)->name = name;
            for (auto value : values)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = value;
                states.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(panel).Append(states);
        };
        group(L"CombinedStates", { L"UnselectedNormal", L"UnselectedPointerOver", L"UnselectedPressed",
            L"SelectedNormal", L"SelectedPointerOver", L"SelectedPressed" });
        group(L"MultiSelectStates", { L"Single", L"Multiple" });
        group(L"DisabledStates", { L"Enabled", L"Disabled" });
        Controls::Border selection;
        selection.Name(L"PART_SelectionVisual");
        selection.IsHitTestVisible(false);
        selection.BorderThickness({ 3, 3, 3, 3 });
        selection.BorderBrush(Media::SolidColorBrush({ 255, 0, 103, 192 }));
        panel.Children().Append(selection);
        Controls::Border common;
        common.Name(L"PART_CommonVisual");
        common.IsHitTestVisible(false);
        panel.Children().Append(common);
        return panel;
    }

    void ItemContainer::child_changed(Visual const& old, Visual const& next)
    {
        if (auto panel = itemRoot.get())
        {
            auto children = panel.Children();
            uint32_t index{};
            if (old && children.IndexOf(old, index)) children.RemoveAt(index);
            if (next && !children.IndexOf(next, index)) children.InsertAt(0, next);
        }
    }

    void ItemContainer::detach()
    {
        checked.revoke();
        unchecked.revoke();
        checkbox = nullptr;
        child_changed(Child(), nullptr);
        itemRoot = nullptr;
        pointer.reset();
        mouse_over(false);
        touch = pen = left = right = contact = false;
    }

    void ItemContainer::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"OnApplyTemplate");
        detach();
        itemRoot = GetTemplateChild(L"PART_ContainerRoot").try_as<Controls::Panel>();
        child_changed(nullptr, Child());
        Control::OnApplyTemplate();
        update_state(false);
    }

    ItemContainer::Peer ItemContainer::OnCreateAutomationPeer()
    {
        return Automation::Peers::ItemContainerAutomationPeer(self().as<Controls::ItemContainer>());
    }

    void ItemContainer::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"OnPropertyChanged", true, key.name);
        if (&key == &TemplateDescriptor) detach();
        Control::replaced(key, old, next);
        if (&key == &ChildDescriptor) child_changed(old.try_as<Visual>(), next.try_as<Visual>());
        if (&key == &IsSelectedDescriptor)
        {
            using Event = Automation::Peers::AutomationEvents;
            bool multiple = bool(MultiSelectMode() & (Multi::Multiple | Multi::Extended));
            auto event = IsSelected() ? (multiple ? Event::SelectionItemPatternOnElementAddedToSelection :
                Event::SelectionItemPatternOnElementSelected) : Event::SelectionItemPatternOnElementRemovedFromSelection;
            if ((multiple || IsSelected()) && Automation::Peers::AutomationPeer::ListenerExists(event))
                if (auto target = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                    target.RaiseAutomationEvent(event);
        }
        if (&key == &IsEnabledDescriptor && !IsEnabled())
        {
            pointer.reset();
            mouse_over(false);
            touch = pen = left = right = contact = false;
        }
        if (&key == &IsEnabledDescriptor || &key == &IsSelectedDescriptor || &key == &MultiSelectModeDescriptor)
            update_state(true);
    }

    void ItemContainer::sync_check()
    {
        if (auto check = checkbox.get())
        {
            auto current = check.IsChecked();
            if (!current || current.Value() != IsSelected()) check.IsChecked(IsSelected());
        }
    }

    void ItemContainer::update_state(bool transitions)
    {
        if (!applied) return;
        auto state = [&](hstring const& name)
        {
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), name, transitions);
        };
        bool selected = IsSelected();
        bool pressed = enabled() && (left || right || contact);
        bool over = enabled() && (mouse || pen || touch);
        bool multiple = bool(MultiSelectMode() & Multi::Multiple);
        state(enabled() ? L"Enabled" : L"Disabled");
        state(selected ? (pressed ? L"SelectedPressed" : over ? L"SelectedPointerOver" : L"SelectedNormal") :
            (pressed ? L"UnselectedPressed" : over ? L"UnselectedPointerOver" : L"UnselectedNormal"));
        state(multiple ? L"Multiple" : L"Single");
        if (multiple && !checkbox.get())
        {
            auto check = GetTemplateChild(L"PART_SelectionCheckbox").try_as<Controls::CheckBox>();
            if (!check && !Template() && itemRoot.get())
            {
                check = Controls::CheckBox();
                check.Name(L"PART_SelectionCheckbox");
                check.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
                check.VerticalAlignment(Xaml::VerticalAlignment::Top);
                check.IsHitTestVisible(false);
                check.IsTabStop(false);
                itemRoot.get().Children().Append(check);
            }
            if (check)
            {
                checkbox = check;
                auto sync = [weak = get_weak()](auto const&, auto const&)
                {
                    if (auto item = weak.get()) item->sync_check();
                };
                checked = check.Checked(auto_revoke, sync);
                unchecked = check.Unchecked(auto_revoke, sync);
            }
        }
        sync_check();
        if (Template()) return;
        if (auto check = checkbox.get()) check.Visibility(multiple ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (auto frame = GetTemplateChild(L"PART_SelectionVisual").try_as<Visual>())
            frame.Opacity(!selected ? 0 : enabled() ? 1 : .4);
        if (auto common = GetTemplateChild(L"PART_CommonVisual").try_as<Controls::Border>())
        {
            common.Background(Media::SolidColorBrush({ 255, 128, 128, 128 }));
            common.Opacity(pressed ? .18 : over ? .1 : 0);
        }
    }

    void ItemContainer::mouse_over(bool value)
    {
        auto prior = mouseOwner.get();
        if (value && prior.get() != this)
        {
            mouseOwner = get_weak();
            if (prior)
            {
                prior->mouse = false;
                prior->update_state(true);
            }
        }
        else if (!value && prior.get() == this) mouseOwner = nullptr;
        mouse = value;
    }

    void ItemContainer::pointer_over(PointerArgs const& e, bool value)
    {
        using Device = UI::Input::PointerDeviceType;
        if (!enabled() && value) return;
        auto input = e.Pointer();
        bool over = mouse || pen || touch;
        bool pressed = left || right || contact;
        if (input.PointerDeviceType() == Device::Mouse)
        {
            mouse_over(value);
            if (!value) left = right = false;
        }
        else
        {
            (input.PointerDeviceType() == Device::Touch ? touch : pen) = value;
            if (!value && pointer == input.PointerId()) contact = false;
        }
        if (!value && pointer == input.PointerId()) pointer.reset();
        if (over != (mouse || pen || touch) || pressed != (left || right || contact)) update_state(true);
    }

    void ItemContainer::OnPointerPressed(PointerArgs const& e)
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"OnPointerPressed");
        using Kind = UI::Input::PointerUpdateKind;
        if (e.Handled() || !enabled()) return;
        auto input = e.Pointer();
        if (pointer && pointer != input.PointerId()) return;
        bool primary = true;
        if (input.PointerDeviceType() == UI::Input::PointerDeviceType::Mouse)
        {
            auto kind = e.GetCurrentPoint(self()).Properties().PointerUpdateKind();
            if (kind != Kind::LeftButtonPressed && kind != Kind::RightButtonPressed) return;
            primary = kind == Kind::LeftButtonPressed;
            (primary ? left : right) = true;
            mouse_over(true);
        }
        else
        {
            contact = true;
            (input.PointerDeviceType() == UI::Input::PointerDeviceType::Touch ? touch : pen) = true;
        }
        pointer = input.PointerId();
        if (primary && (can_select() || can_invoke())) e.Handled(invoke(Trigger::PointerPressed, e.OriginalSource()));
        update_state(true);
    }

    void ItemContainer::OnPointerReleased(PointerArgs const& e)
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"OnPointerReleased");
        using Kind = UI::Input::PointerUpdateKind;
        if (pointer != e.Pointer().PointerId() || !(left || right || contact)) return;
        bool primary = true;
        if (e.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Mouse)
        {
            auto kind = e.GetCurrentPoint(self()).Properties().PointerUpdateKind();
            primary = kind == Kind::LeftButtonReleased;
            if (primary) left = false;
            else if (kind == Kind::RightButtonReleased) right = false;
        }
        else contact = false;
        if (!(left || right || contact))
        {
            pointer.reset();
            if (primary && !e.Handled() && (can_select() || can_invoke()))
                e.Handled(invoke(Trigger::PointerReleased, e.OriginalSource()));
        }
        update_state(true);
    }

    void ItemContainer::OnTapped(Input::TappedRoutedEventArgs const& e)
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"OnTapped");
        if (enabled() && !e.Handled() && (can_select() || can_invoke()))
            e.Handled(invoke(Trigger::Tap, e.OriginalSource()));
    }

    void ItemContainer::OnDoubleTapped(Input::DoubleTappedRoutedEventArgs const& e)
    {
        if (enabled() && !e.Handled() && (can_select() || can_invoke()))
            e.Handled(invoke(Trigger::DoubleTap, e.OriginalSource()));
    }

    void ItemContainer::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"OnKeyDown");
        using Key = winrt::Windows::System::VirtualKey;
        if (e.Handled() || !enabled() || !(can_select() || can_invoke())) return;
        if (e.Key() == Key::Enter || e.Key() == Key::Space)
            e.Handled(invoke(e.Key() == Key::Enter ? Trigger::EnterKey : Trigger::SpaceKey, e.OriginalSource()));
    }

    bool ItemContainer::invoke(Trigger trigger, Object const& source)
    {
        mux::runtime::trace_control(*this, L"ItemContainer", L"RaiseItemInvoked");
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::ItemContainer, Controls::ItemContainerInvokedEventArgs>;
        auto args = make<ItemContainerInvokedEventArgs>(trigger, source);
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.ItemContainer.ItemInvoked", self().as<Controls::ItemContainer>(), args);
        return args.Handled();
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ContainerImpl = Controls::implementation::ItemContainer;

    hstring ItemContainerAutomationPeer::child_name()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
        {
            if (auto value = item.Child().try_as<winrt::Windows::Foundation::IStringable>()) return value.ToString();
        }
        return {};
    }

    hstring ItemContainerAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty()) name = child_name();
        return name.empty() ? GetLocalizedControlTypeCore() : name;
    }

    hstring ItemContainerAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"ItemContainerDefaultControlName", L"ItemContainer");
    }

    ItemContainerAutomationPeer::Object ItemContainerAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
        {
            auto impl = get_self<ContainerImpl>(item);
            if (pattern == Pattern::SelectionItem && impl->can_select())
                return get_strong().as<Automation::Provider::ISelectionItemProvider>();
            if (pattern == Pattern::Invoke && impl->can_invoke())
                return get_strong().as<Automation::Provider::IInvokeProvider>();
        }
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    bool ItemContainerAutomationPeer::IsSelected()
    {
        auto item = Owner().try_as<Controls::ItemContainer>();
        return item && item.IsSelected();
    }

    ItemContainerAutomationPeer::Provider ItemContainerAutomationPeer::SelectionContainer()
    {
        auto item = Owner();
        if (!item) return nullptr;
        for (auto parent = Media::VisualTreeHelper::GetParent(item); parent; parent = Media::VisualTreeHelper::GetParent(parent))
        {
            if (auto element = parent.try_as<Xaml::UIElement>())
                if (auto target = CreatePeerForElement(element); target && target.try_as<Automation::Provider::ISelectionProvider>())
                    return ProviderFromPeer(target);
        }
        return nullptr;
    }

    void ItemContainerAutomationPeer::Select()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
            if (get_self<ContainerImpl>(item)->can_select()) item.IsSelected(true);
    }

    void ItemContainerAutomationPeer::RemoveFromSelection()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>()) item.IsSelected(false);
    }

    void ItemContainerAutomationPeer::Invoke()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
            if (auto impl = get_self<ContainerImpl>(item); impl->can_invoke())
                impl->invoke(Controls::ItemContainerInteractionTrigger::AutomationInvoke, nullptr);
    }
}

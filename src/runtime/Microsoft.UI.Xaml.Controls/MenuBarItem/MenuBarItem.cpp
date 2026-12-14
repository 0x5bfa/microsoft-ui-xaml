// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuBar/MenuBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuBarItem/MenuBarItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyout.mux.h"
#include "Controls.MenuBarItemFlyout.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MenuBarItemAutomationPeer/MenuBarItemAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    MenuBarItem::MenuBarItem()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::MenuBarItem>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    MenuBarItem::~MenuBarItem()
    {
        try { detach_button(); }
        catch (hresult_error const&) { /* The template is disconnected. */ }
    }

    void MenuBarItem::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        Control::OnProcessKeyboardAccelerators(args);
        for (auto const& entry : Items())
        {
            if (args.Handled()) break;
            if (entry.IsEnabled() && entry.Visibility() == Xaml::Visibility::Visible)
                entry.TryInvokeKeyboardAccelerator(args);
        }
    }

    Controls::MenuBar MenuBarItem::bar()
    {
        for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
            if (auto value = parent.try_as<Controls::MenuBar>()) return value;
        return nullptr;
    }

    MenuBarItem::Visual MenuBarItem::default_content()
    {
        Controls::Button part;
        part.Name(L"ContentButton");
        part.IsTabStop(false);
        part.Padding({ 12, 6, 12, 6 });
        Automation::AutomationProperties::SetAccessibilityView(part, Automation::Peers::AccessibilityView::Raw);
        get_self<Xaml::implementation::FrameworkElement>(part.as<Element>())->scopeRoot = true;
        template_binding(part, Controls::ContentControl::ContentProperty(), TitleProperty());
        return part;
    }

    void MenuBarItem::detach_button()
    {
        if (auto part = button.get())
        {
            part.UnregisterPropertyChangedCallback(Primitives::ButtonBase::IsPressedProperty(), pressedToken);
            part.UnregisterPropertyChangedCallback(Primitives::ButtonBase::IsPointerOverProperty(), overToken);
            if (part.ContextFlyout() == menu.get()) part.ContextFlyout(nullptr);
        }
        button = {};
    }

    void MenuBarItem::OnApplyTemplate()
    {
        detach_button();
        if (!listening)
        {
            listening = true;
            AddEvent<Input::PointerEventHandler>(L"Microsoft.UI.Xaml.UIElement.PointerPressed",
                [weak = get_weak()](auto const&, auto const& args)
                {
                    if (auto item = weak.get(); item && item->enabled() && !item->is_open())
                    {
                        args.Handled(true);
                        item->open();
                    }
                }, true);
            AccessKeyInvoked([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto item = weak.get(); item && item->enabled())
                {
                    item->open();
                    args.Handled(true);
                }
            });
        }

        if (!menu.get())
        {
            Controls::MenuBarItemFlyout flyout;
            flyout.Placement(Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft);
            flyout.Opened([weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get()) item->flyout_changed(true);
            });
            flyout.Closed([weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get()) item->flyout_changed(false);
            });
            menu.set(flyout);
            refresh();
        }

        if (auto part = GetTemplateChild(L"ContentButton").try_as<Controls::Button>())
        {
            button = part;
            part.IsAccessKeyScope(true);
            part.ContextFlyout(menu.get());
            auto changed = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get()) item->update_state(false);
            };
            pressedToken = part.RegisterPropertyChangedCallback(Primitives::ButtonBase::IsPressedProperty(), changed);
            overToken = part.RegisterPropertyChangedCallback(Primitives::ButtonBase::IsPointerOverProperty(), changed);
        }
    }

    void MenuBarItem::refresh()
    {
        if (auto flyout = menu.get())
        {
            std::vector<Controls::MenuFlyoutItemBase> values;
            for (auto const& item : Items()) values.push_back(item);
            flyout.Items().ReplaceAll(values);
            if (values.empty()) close();
        }
    }

    void MenuBarItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            close();
            detach_button();
        }
        Control::replaced(key, old, next);
        if (&key == &VisibilityDescriptor)
            if (auto owner = bar()) get_self<MenuBar>(owner)->update_positions();
        if ((&key == &IsEnabledDescriptor && !IsEnabled()) ||
            (&key == &VisibilityDescriptor && Visibility() != Xaml::Visibility::Visible)) close();
    }

    void MenuBarItem::update_state(bool transitions)
    {
        if (!applied) return;
        auto part = button.get();
        auto state = part && part.IsPressed() ? L"Pressed" : part && part.IsPointerOver() ? L"PointerOver" :
            is_open() ? L"Selected" : L"Normal";
        if (Template()) go_to_state(state, transitions);
        else if (part)
        {
            auto suffix = std::wstring_view(state) == L"Normal" ? L"" : state;
            part.SetThemeResourceBinding(Controls::Control::BackgroundProperty(), L"MenuBarItemBackground" + hstring(suffix));
        }
    }

    void MenuBarItem::flyout_changed(bool open)
    {
        if (auto owner = bar())
        {
            auto& active = get_self<MenuBar>(owner)->active;
            if (open) active = self().as<Controls::MenuBarItem>();
            else if (active.get() == self()) active = {};
        }
        auto flyout = menu.get();
        if (open)
        {
            if (auto view = get_self<MenuFlyout>(flyout.as<Controls::MenuFlyout>())->presenter.get())
                view.KeyDown([weak = get_weak()](auto const&, auto const& args)
                {
                    if (auto item = weak.get()) item->navigate(args, true);
                });
        }
        else flyout.OverlayInputPassThroughElement(nullptr);
        update_state(false);
        if (auto current = peer.get())
            current.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                box_value(int32_t(!open)), box_value(int32_t(open)));
    }

    bool MenuBarItem::is_open()
    {
        auto flyout = menu.get();
        return flyout && flyout.IsOpen();
    }

    void MenuBarItem::open()
    {
        if (!enabled() || is_open() || !Items().Size()) return;
        ApplyTemplate();
        auto flyout = menu.get();
        if (!flyout) return;
        if (auto owner = bar())
        {
            if (auto previous = get_self<MenuBar>(owner)->active.get(); previous && previous != self())
            {
                auto item = get_self<MenuBarItem>(previous);
                item->close();
                if (item->is_open()) return;
            }
            flyout.OverlayInputPassThroughElement(owner);
        }
        Focus(Xaml::FocusState::Programmatic);
        auto part = button.get();
        flyout.as<Primitives::FlyoutBase>().ShowAt(part ? part.as<Element>() : element());
        if (!flyout.IsOpen()) flyout.OverlayInputPassThroughElement(nullptr);
    }

    void MenuBarItem::close() { if (auto flyout = menu.get()) flyout.Hide(); }
    void MenuBarItem::invoke() { if (is_open()) close(); else open(); }

    void MenuBarItem::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        if (auto owner = bar(); owner && get_self<MenuBar>(owner)->active.get()) open();
    }

    void MenuBarItem::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!enabled() || args.KeyStatus().IsMenuKeyDown) return;
        auto key = args.Key();
        if (key == Key::Down || key == Key::Space || key == Key::Enter || key == Key::GamepadA)
        {
            args.Handled(true);
            open();
        }
        else navigate(args, false);
    }

    void MenuBarItem::navigate(Input::KeyRoutedEventArgs const& args, bool switchMenu)
    {
        auto key = args.Key();
        bool right = key == Key::Right || key == Key::GamepadDPadRight;
        if (!right && key != Key::Left && key != Key::GamepadDPadLeft) return;
        auto owner = bar();
        if (!owner) return;
        auto list = owner.Items();
        uint32_t index{};
        if (!list.IndexOf(self().as<Controls::MenuBarItem>(), index)) return;
        args.Handled(true);
        int step = right != (FlowDirection() == Xaml::FlowDirection::RightToLeft) ? 1 : -1;
        int count = int(list.Size());
        for (int offset = 1; offset < count; ++offset)
        {
            auto next = list.GetAt(uint32_t((int(index) + count + step * offset) % count));
            if (!next.IsEnabled() || !next.IsTabStop() || next.Visibility() != Xaml::Visibility::Visible) continue;
            if (switchMenu)
            {
                close();
                if (is_open()) return;
            }
            if (!next.Focus(Xaml::FocusState::Keyboard)) continue;
            if (switchMenu) get_self<MenuBarItem>(next)->open();
            return;
        }
    }

    MenuBarItem::Peer MenuBarItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::MenuBarItemAutomationPeer(self().as<Controls::MenuBarItem>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Item = Controls::implementation::MenuBarItem;

    hstring MenuBarItemAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty()) if (auto item = Owner().try_as<Controls::MenuBarItem>()) return item.Title();
        return name;
    }

    AutomationPeer::Object MenuBarItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Invoke || pattern == Pattern::ExpandCollapse) return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Automation::ExpandCollapseState MenuBarItemAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::MenuBarItem>();
        return item && get_self<Item>(item)->is_open() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void MenuBarItemAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        get_self<Item>(Owner().as<Controls::MenuBarItem>())->invoke();
    }

    void MenuBarItemAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        get_self<Item>(Owner().as<Controls::MenuBarItem>())->open();
    }

    void MenuBarItemAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::MenuBarItem>()) get_self<Item>(item)->close();
    }
}

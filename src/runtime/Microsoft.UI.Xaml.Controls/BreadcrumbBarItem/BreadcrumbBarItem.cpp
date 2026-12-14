// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BreadcrumbBarItem/BreadcrumbBarItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/BreadcrumbBarItemAutomationPeer/BreadcrumbBarItemAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using AP = Automation::AutomationProperties;
        using ButtonBase = Primitives::ButtonBase;
        using View = Automation::Peers::AccessibilityView;

        wchar_t const* common_state(bool enabled, bool pressed, bool over)
        {
            return !enabled ? L"Disabled" : pressed ? L"Pressed" : over ? L"PointerOver" : L"Normal";
        }
    }

    BreadcrumbBarItem::BreadcrumbBarItem()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::BreadcrumbBarItem>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    BreadcrumbBarItem::~BreadcrumbBarItem()
    {
        try { DisconnectButton(); }
        catch (hresult_error const&) { /* The template may have been disconnected during teardown. */ }
    }

    BreadcrumbBarItem::Peer BreadcrumbBarItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::BreadcrumbBarItemAutomationPeer(self().as<Controls::BreadcrumbBarItem>());
    }

    void BreadcrumbBarItem::SetFactory(Xaml::IElementFactory const& factory, Visual const& element)
    {
        m_factory.set(factory);
        m_factoryElement.set(element);
    }

    void BreadcrumbBarItem::Recycle(Xaml::ElementFactoryRecycleArgs const& args)
    {
        if (m_index >= 0) Reset();
        auto factory = m_factory.get();
        if (!factory) return;
        auto child = m_factoryElement.get();
        SetFactory(nullptr, nullptr);
        if (child)
        {
            if (auto presenter = GetTemplateChild(m_dropdown ? L"PART_EllipsisDropDownItemContentPresenter" :
                m_last ? L"PART_LastItemContentPresenter" : L"PART_ItemContentPresenter").try_as<Controls::ContentPresenter>())
                presenter.Content(nullptr);
            Xaml::ElementFactoryRecycleArgs recycle;
            recycle.Element(child);
            recycle.Parent(args.Parent());
            factory.RecycleElement(recycle);
        }
        else factory.RecycleElement(args);
    }

    void BreadcrumbBarItem::Prepare(Controls::BreadcrumbBar const& bar, int32_t index, bool last, bool dropdown)
    {
        auto ellipsis = !dropdown && !index;
        bool roleChanged = m_dropdown != dropdown || m_last != last || m_ellipsis != ellipsis;
        m_owner = bar;
        m_index = index;
        m_ellipsis = ellipsis;
        m_last = last;
        m_dropdown = dropdown;
        if (applied)
        {
            if (roleChanged && !Template())
            {
                DisconnectButton();
                clear_template_bindings();
                template_child(nullptr);
                template_child(default_content());
            }
            AttachParts();
            update_state(false);
        }
    }

    void BreadcrumbBarItem::Reset()
    {
        m_owner = {};
        m_index = -1;
        m_pressed = m_over = false;
        m_pointerId = 0;
        DisconnectButton();
        if (m_hidden)
        {
            update(IsTabStopDescriptor, Source::Coercion, std::nullopt);
            update(IsHitTestVisibleDescriptor, Source::Coercion, std::nullopt);
        }
        m_hidden = false;
        for (auto property : { AP::AccessibilityViewProperty(), AP::PositionInSetProperty(), AP::SizeOfSetProperty() })
            update(mux::runtime::descriptor(property), Source::Inherited, std::nullopt);
        update(FlowDirectionDescriptor, Source::Inherited, std::nullopt);
    }

    void BreadcrumbBarItem::SetVisibleInSet(bool visible, int32_t position, int32_t size)
    {
        bool hidden = !visible;
        if (m_hidden != hidden)
        {
            m_hidden = hidden;
            auto disabled = m_hidden ? std::optional<Object>{ box_value(false) } : std::nullopt;
            update(IsTabStopDescriptor, Source::Coercion, disabled);
            update(IsHitTestVisibleDescriptor, Source::Coercion, disabled);
        }
        update(mux::runtime::descriptor(AP::AccessibilityViewProperty()), Source::Inherited,
            box_value(visible ? View::Content : View::Raw));
        if (visible && !m_ellipsis)
        {
            update(mux::runtime::descriptor(AP::PositionInSetProperty()), Source::Inherited, box_value(position));
            update(mux::runtime::descriptor(AP::SizeOfSetProperty()), Source::Inherited, box_value(size));
        }
    }

    void BreadcrumbBarItem::DisconnectButton()
    {
        m_click.revoke();
        if (auto button = m_button.get())
        {
            button.UnregisterPropertyChangedCallback(ButtonBase::IsPressedProperty(), m_pressedToken);
            button.UnregisterPropertyChangedCallback(ButtonBase::IsPointerOverProperty(), m_overToken);
            button.UnregisterPropertyChangedCallback(IsEnabledProperty(), m_enabledToken);
        }
        m_button = {};
    }

    void BreadcrumbBarItem::AttachParts()
    {
        DisconnectButton();
        if (m_dropdown) return;
        if (auto button = GetTemplateChild(L"PART_ItemButton").try_as<Controls::Button>())
        {
            m_button = button;
            m_click = button.Click(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get()) item->invoke();
            });
            auto changed = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get()) item->UpdateButtonState(true);
            };
            m_pressedToken = button.RegisterPropertyChangedCallback(ButtonBase::IsPressedProperty(), changed);
            m_overToken = button.RegisterPropertyChangedCallback(ButtonBase::IsPointerOverProperty(), changed);
            m_enabledToken = button.RegisterPropertyChangedCallback(IsEnabledProperty(), changed);
        }
    }

    void BreadcrumbBarItem::OnApplyTemplate()
    {
        AttachParts();
    }

    void BreadcrumbBarItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) DisconnectButton();
        ContentControl::replaced(key, old, next);
        if (&key == &FlowDirectionDescriptor || &key == &IsEnabledDescriptor) update_state(true);
    }

    void BreadcrumbBarItem::UpdateButtonState(bool transitions)
    {
        if (auto button = m_button.get())
        {
            hstring state = common_state(IsEnabled() && button.IsEnabled(), button.IsPressed(), button.IsPointerOver());
            Xaml::VisualStateManager::GoToState(button, m_last ? L"Current" + state : state, transitions);
        }
    }

    void BreadcrumbBarItem::update_state(bool transitions)
    {
        if (!applied || !visual.get()) return;
        go_to_state(m_dropdown ? L"EllipsisDropDown" : L"Inline", false);
        if (m_dropdown)
        {
            auto state = common_state(IsEnabled(), m_pressed, m_over);
            go_to_state(state, transitions);
            if (!Template())
            {
                auto suffix = std::wstring_view(state) == L"Normal" ? L"" : state;
                visual.get().as<Element>().SetThemeResourceBinding(Controls::Panel::BackgroundProperty(),
                    L"BreadcrumbBarEllipsisDropDownItemBackground" + hstring(suffix));
                if (auto part = GetTemplateChild(L"PART_EllipsisDropDownItemContentPresenter").try_as<Element>())
                    part.SetThemeResourceBinding(Controls::ContentPresenter::ForegroundProperty(),
                        *suffix ? L"BreadcrumbBarEllipsisDropDownItemForeground" + hstring(suffix) : hstring(L"BreadcrumbBarForegroundBrush"));
            }
            return;
        }
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        go_to_state(m_ellipsis ? (rtl ? L"EllipsisRTL" : L"Ellipsis") :
            m_last ? L"LastItem" : rtl ? L"DefaultRTL" : L"Default", transitions);
        if (!Template() && !m_last)
        {
            if (auto chevron = GetTemplateChild(L"PART_ChevronTextBlock").try_as<Controls::TextBlock>())
            {
                chevron.Text(rtl ? L"\xE973" : L"\xE974");
                auto grid = visual.get().as<Controls::Grid>();
                auto columns = grid.ColumnDefinitions();
                columns.GetAt(0).Width({ 1, rtl ? GridUnitType::Auto : GridUnitType::Star });
                columns.GetAt(1).Width({ 1, rtl ? GridUnitType::Star : GridUnitType::Auto });
                Controls::Grid::SetColumn(chevron, rtl ? 0 : 1);
                if (auto button = m_button.get()) Controls::Grid::SetColumn(button, rtl ? 1 : 0);
            }
        }
        UpdateButtonState(transitions);
    }

    Controls::Flyout BreadcrumbBarItem::EllipsisFlyout()
    {
        if (auto flyout = GetTemplateChild(L"PART_EllipsisFlyout").try_as<Controls::Flyout>()) return flyout;
        Controls::Flyout flyout;
        flyout.ShouldConstrainToRootBounds(false);
        return flyout;
    }

    void BreadcrumbBarItem::invoke()
    {
        auto bar = m_owner.get();
        if (!bar || !IsEnabled() || m_index < 0) return;
        auto owner = get_self<BreadcrumbBar>(bar);
        if (m_ellipsis) owner->OpenFlyout(self().as<Controls::BreadcrumbBarItem>());
        else
        {
            // Closing the flyout may recycle its items or run application code.
            auto data = Content();
            int32_t index = m_index - 1;
            if (m_dropdown) owner->CloseFlyout();
            owner->RaiseItemClicked(data, index);
        }
    }

    void BreadcrumbBarItem::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = mux::runtime::Key;
        auto key = args.Key();
        if (key == Key::Enter || key == Key::Space || args.OriginalKey() == Key::GamepadA)
        {
            args.Handled(true);
            invoke();
        }
        else if (m_dropdown && (key == Key::Up || key == Key::Down))
        {
            if (auto list = visual_parent().try_as<Controls::ItemsRepeater>())
            {
                int step = key == Key::Up ? -1 : 1;
                int count = list.ItemsSourceView().Count();
                for (int i = list.GetElementIndex(self()) + step; i >= 0 && i < count; i += step)
                    if (list.GetOrCreateElement(i).Focus(Xaml::FocusState::Keyboard))
                    {
                        args.Handled(true);
                        break;
                    }
            }
        }
    }

    bool BreadcrumbBarItem::Track(PointerArgs const& args)
    {
        if (!m_dropdown) return false;
        auto id = args.Pointer().PointerId();
        if (!m_pointerId) m_pointerId = id;
        return m_pointerId == id;
    }

    void BreadcrumbBarItem::OnPointerEntered(PointerArgs const& args)
    {
        if (Track(args) && !m_over)
        {
            m_over = true;
            update_state(true);
        }
    }

    void BreadcrumbBarItem::OnPointerMoved(PointerArgs const& args) { OnPointerEntered(args); }
    void BreadcrumbBarItem::OnPointerExited(PointerArgs const& args) { CancelPointer(args); }
    void BreadcrumbBarItem::OnPointerCanceled(PointerArgs const& args) { CancelPointer(args); }
    void BreadcrumbBarItem::OnPointerCaptureLost(PointerArgs const& args) { CancelPointer(args); }

    void BreadcrumbBarItem::CancelPointer(PointerArgs const& args)
    {
        if (!Track(args)) return;
        m_pressed = m_over = false;
        m_pointerId = 0;
        update_state(true);
    }

    void BreadcrumbBarItem::OnPointerPressed(PointerArgs const& args)
    {
        if (!Track(args) || !IsEnabled()) return;
        m_pressed = args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Mouse ||
            args.GetCurrentPoint(self()).Properties().IsLeftButtonPressed();
        if (m_pressed) update_state(true);
    }

    void BreadcrumbBarItem::OnPointerReleased(PointerArgs const& args)
    {
        if (!Track(args) || !m_pressed) return;
        m_pressed = false;
        update_state(true);
        invoke();
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring BreadcrumbBarItemAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"BreadcrumbBarItemLocalizedControlType", L"breadcrumb bar item");
    }

    void BreadcrumbBarItemAutomationPeer::Invoke()
    {
        if (auto item = Owner().try_as<Controls::BreadcrumbBarItem>())
            get_self<Controls::implementation::BreadcrumbBarItem>(item)->invoke();
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBar/AppBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "Controls.Primitives.AppBarTemplateSettings.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AppBarAutomationPeer/AppBarAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using AppBarEvent = winrt::Windows::Foundation::EventHandler<Object>;
    using Mode = Controls::AppBarClosedDisplayMode;

    AppBar::AppBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::AppBar>())));
    }

    Object AppBar::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return ContentControl::initial(key);
    }

    Primitives::AppBarTemplateSettings AppBar::TemplateSettings()
    {
        tracking.check_thread();
        if (!settings.get()) settings.set(make<Primitives::implementation::AppBarTemplateSettings>());
        return settings.get();
    }

    AppBar::Peer AppBar::OnCreateAutomationPeer()
    {
        return Automation::Peers::AppBarAutomationPeer(self().as<Controls::AppBar>());
    }

    Controls::Grid AppBar::make_row(bool commands)
    {
        Controls::Grid row;
        row.Name(L"LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(row.as<Element>())->scopeRoot = true;
        for (int i = 0; i < (commands ? 3 : 2); ++i)
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, i == 0 ? GridUnitType::Star : GridUnitType::Auto });
            row.ColumnDefinitions().Append(column);
        }
        Controls::ContentControl content;
        content.Name(L"ContentControl");
        content.IsTabStop(false);
        template_binding(content, ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(content, ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(content, ContentProperty(), ContentProperty());
        row.Children().Append(content);

        Controls::Button button;
        button.Name(commands ? L"MoreButton" : L"ExpandButton");
        button.Content(box_value(hstring(L"\u2026")));
        button.Width(48);
        button.MinHeight(24);
        button.VerticalAlignment(Xaml::VerticalAlignment::Top);
        Controls::Grid::SetColumn(button, commands ? 2 : 1);
        row.Children().Append(button);
        return row;
    }

    Xaml::UIElement AppBar::default_content()
    {
        if (auto current = visual.get()) return current;
        return make_row(false);
    }

    void AppBar::OnApplyTemplate()
    {
        clicked.revoke();
        stateChanged.revoke();
        display = {};
        auto button = GetTemplateChild(L"ExpandButton").try_as<Primitives::ButtonBase>();
        if (!button) button = GetTemplateChild(L"MoreButton").try_as<Primitives::ButtonBase>();
        more = button;
        if (button)
        {
            clicked = button.Click(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto bar = weak.get()) bar->toggle_expansion();
            });
            update_more();
        }
        if (auto frame = visual.get().try_as<Element>(); frame && Template())
            for (auto const& group : Xaml::VisualStateManager::GetVisualStateGroups(frame))
                if (group.Name() == L"DisplayModeStates")
                {
                    display = group;
                    stateChanged = group.CurrentStateChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
                    {
                        if (auto bar = weak.get()) bar->finish_transition();
                    });
                    break;
                }
    }

    void AppBar::update_more()
    {
        if (auto button = more.get())
        {
            auto& child = node(button);
            auto name = IsOpen() ? bar_resource(L"UIA_LESS_BUTTON", L"Less") : bar_resource(L"UIA_MORE_BUTTON", L"More");
            auto tip = IsOpen() ? bar_resource(L"TEXT_HUB_SEE_LESS", L"See less") : bar_resource(L"TEXT_HUB_SEE_MORE", L"See more");
            child.update(descriptor(Automation::AutomationProperties::NameProperty()), Source::Inherited, box_value(name));
            child.update(descriptor(Controls::ToolTipService::ToolTipProperty()), Source::Inherited, box_value(tip));
        }
    }

    Controls::Page AppBar::page()
    {
        auto parent = visual_parent().try_as<Controls::Page>();
        if (parent && (parent.TopAppBar() == self() || parent.BottomAppBar() == self())) return parent;
        return nullptr;
    }

    bool AppBar::contains(Visual const& target)
    {
        for (auto current = target; current; current = node(current).visual_parent())
            if (current == self()) return true;
        return false;
    }

    void AppBar::changing_root(bool connected)
    {
        if (loadedToken.value) Loaded(std::exchange(loadedToken, event_token{}));
        live = reportedOpen = false;
        pendingEvent.set(nullptr);
        previousFocus = {};
        update_dismiss();
        if (connected)
        {
            // Register before connect() decides whether to defer Loaded.
            loadedToken = Loaded([weak = get_weak()](auto const&, auto const&)
            {
                if (auto bar = weak.get(); bar && bar->XamlRoot())
                {
                    bar->live = true;
                    if (bar->IsOpen()) bar->open_changed();
                }
            });
        }
    }

    void AppBar::update_dismiss()
    {
        constexpr auto name = L"Microsoft.UI.Xaml.UIElement.PointerPressed";
        auto target = live && IsOpen() && !IsSticky() && !hosted_in_flyout() && XamlRoot() ? XamlRoot().Content() : nullptr;
        if (auto old = dismissRoot.get())
        {
            if (target == old) return;
            node(old).RemoveEvent(name, pointerToken);
        }
        dismissRoot = target;
        if (target)
            pointerToken = node(target).AddEvent<Input::PointerEventHandler>(name,
                [weak = get_weak()](auto const&, Input::PointerRoutedEventArgs const& args)
                {
                    if (auto bar = weak.get(); bar && !bar->contains(args.OriginalSource().try_as<Visual>()))
                    {
                        bar->IsOpen(false);
                        args.Handled(true);
                    }
                }, true);
    }

    void AppBar::open_changed()
    {
        if (!live || reportedOpen == IsOpen()) return;
        bool opening = reportedOpen = IsOpen();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        auto value = args.as<Object>();
        pendingEvent.set(nullptr);
        if (opening) overridable().OnOpening(value);
        else overridable().OnClosing(value);
        if (!live || opening != IsOpen()) return;
        pendingEvent.set(value);
        update_state(true);
    }

    void AppBar::finish_transition()
    {
        auto value = pendingEvent.get();
        if (!value) return;
        pendingEvent.set(nullptr);
        if (IsOpen()) overridable().OnOpened(value);
        else overridable().OnClosed(value);
    }

    void AppBar::OnOpening(Object const& args)
    {
        update_more();
        update_dismiss();
        if (!IsSticky() && !hosted_in_flyout() && host() && !contains(host()->focused.get()))
        {
            previousFocus = host()->focused;
            if (auto first = Input::FocusManager::FindFirstFocusableElement(self()).try_as<Visual>())
                first.Focus(Xaml::FocusState::Programmatic);
        }
        raise<AppBarEvent>(L"Microsoft.UI.Xaml.Controls.AppBar.Opening", self(), args);
    }

    void AppBar::OnOpened(Object const& args)
    {
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Show, self());
        raise<AppBarEvent>(L"Microsoft.UI.Xaml.Controls.AppBar.Opened", self(), args);
    }

    void AppBar::OnClosing(Object const& args)
    {
        update_more();
        update_dismiss();
        if (auto previous = previousFocus.get(); previous && previous.XamlRoot() == XamlRoot() && host() &&
            (!host()->focused.get() || contains(host()->focused.get())))
            previous.Focus(Xaml::FocusState::Programmatic);
        previousFocus = {};
        raise<AppBarEvent>(L"Microsoft.UI.Xaml.Controls.AppBar.Closing", self(), args);
    }

    void AppBar::OnClosed(Object const& args)
    {
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Hide, self());
        raise<AppBarEvent>(L"Microsoft.UI.Xaml.Controls.AppBar.Closed", self(), args);
    }

    void AppBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            clicked.revoke();
            stateChanged.revoke();
            display = {};
            more = {};
            finish_transition();
        }
        ContentControl::replaced(key, old, next);
        if (&key == &IsOpenDescriptor)
        {
            open_changed();
            using Events = Automation::Peers::AutomationEvents;
            auto eventId = IsOpen() ? Events::MenuOpened : Events::MenuClosed;
            auto current = peer.get();
            if (!current && (Peer::ListenerExists(eventId) || Peer::ListenerExists(Events::PropertyChanged)))
                current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self());
            if (current)
            {
                current.RaiseAutomationEvent(eventId);
                auto before = box_value(int32_t(!IsOpen())), after = box_value(int32_t(IsOpen()));
                current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(), before, after);
                current.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(), before, after);
            }
            if (!live) update_state(false);
        }
        if (&key == &IsStickyDescriptor) update_dismiss();
        if (&key == &ClosedDisplayModeDescriptor || &key == &IsEnabledDescriptor) update_state(true);
    }

    bool AppBar::opens_up()
    {
        if (auto parent = page()) return parent.BottomAppBar() == self();
        if (auto current = XamlRoot())
        {
            auto top = absolute().Y;
            return top + expansion_height() > current.Size().Height && top > current.Size().Height - top - compactHeight;
        }
        return false;
    }

    void AppBar::update_state(bool transitions)
    {
        if (!applied) { finish_transition(); return; }
        auto mode = ClosedDisplayMode();
        bool open = IsOpen();
        if (!Template())
        {
            if (auto content = GetTemplateChild(L"ContentControl").try_as<Element>())
                content.Visibility(open || mode == Mode::Compact ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto button = more.get())
                button.Height(hosted_in_flyout() ? 40 : !open && mode == Mode::Minimal ? minimalHeight : compactHeight);
        }
        go_to_state(IsEnabled() ? L"Normal" : L"Disabled", transitions);
        auto parent = page();
        go_to_state(!parent ? L"Undocked" : parent.TopAppBar() == self() ? L"Top" : L"Bottom", transitions);
        auto name = hstring(mode == Mode::Compact ? L"Compact" : mode == Mode::Minimal ? L"Minimal" : L"Hidden") +
            (!open ? L"Closed" : opens_up() ? L"OpenUp" : L"OpenDown");
        auto group = display.get();
        bool current = group && group.CurrentState() && group.CurrentState().Name() == name;
        if (!go_to_state(name, transitions) || !group || current) finish_transition();
    }

    void AppBar::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!args.Handled() && args.Key() == Key::Escape && IsOpen() && !IsSticky())
        {
            if (auto parent = page())
            {
                for (auto const& bar : { parent.TopAppBar(), parent.BottomAppBar() })
                    if (bar && !bar.IsSticky()) bar.IsOpen(false);
            }
            else IsOpen(false);
            args.Handled(true);
        }
    }

    void AppBar::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        if (IsOpen() && !IsSticky()) args.Handled(true);
        else if (!IsOpen() && ClosedDisplayMode() == Mode::Minimal)
        {
            IsOpen(true);
            args.Handled(true);
        }
    }

    void AppBar::OnRightTapped(Input::RightTappedRoutedEventArgs const& args)
    {
        if (!IsOpen() || args.Handled() || args.PointerDeviceType() != UI::Input::PointerDeviceType::Mouse) return;
        if (auto parent = page())
        {
            for (auto const& bar : { parent.TopAppBar(), parent.BottomAppBar() })
                if (bar) bar.IsOpen(!bar.IsOpen());
            args.Handled(true);
        }
    }

    void AppBar::update_settings(float width)
    {
        auto data = get_self<Primitives::implementation::AppBarTemplateSettings>(TemplateSettings());
        data->update(data->ClipRectDescriptor, Source::Inherited, box_value(Rect{ 0, 0, width, contentHeight }));
        auto set = [data](Property const& delta, Property const& negative, double value)
        {
            data->update(delta, Source::Inherited, box_value(value));
            data->update(negative, Source::Inherited, box_value(-value));
        };
        set(data->CompactVerticalDeltaDescriptor, data->NegativeCompactVerticalDeltaDescriptor, compactHeight - contentHeight);
        set(data->MinimalVerticalDeltaDescriptor, data->NegativeMinimalVerticalDeltaDescriptor, minimalHeight - contentHeight);
        set(data->HiddenVerticalDeltaDescriptor, data->NegativeHiddenVerticalDeltaDescriptor, -contentHeight);
    }

    AppBar::Size AppBar::MeasureOverride(Size const& available)
    {
        auto height = [&](hstring const& key, float fallback)
        {
            if (auto value = resource(key)) return float(unbox_value_or<double>(*value, fallback));
            return fallback;
        };
        auto result = ContentControl::MeasureOverride(available);
        contentHeight = result.Height;
        auto minimum = height(L"AppBarThemeCompactHeight", 48);
        minimalHeight = height(L"AppBarThemeMinimalHeight", 24);
        if (!uses_content_height()) compactHeight = minimum;
        else if (!IsOpen()) compactHeight = std::max(minimum, contentHeight);
        if (page() && std::isfinite(available.Width)) result.Width = available.Width;
        result.Height = ClosedDisplayMode() == Mode::Compact ? compactHeight :
            ClosedDisplayMode() == Mode::Minimal ? minimalHeight : 0.f;
        update_settings(result.Width);
        return result;
    }

    AppBar::Size AppBar::ArrangeOverride(Size const& size)
    {
        update_settings(size.Width);
        auto height = std::max(contentHeight, size.Height);
        if (auto child = visual.get(); child && !Template())
        {
            child.Arrange({ 0, IsOpen() && opens_up() ? size.Height - height : 0, size.Width, height });
            if (!IsOpen() && size.Height < height)
            {
                auto clip = child.Clip().try_as<Media::RectangleGeometry>();
                if (!clip) { clip = Media::RectangleGeometry(); child.Clip(clip); }
                clip.Rect({ 0, 0, size.Width, size.Height });
            }
            else if (child.Clip()) child.Clip(nullptr);
        }
        else ContentControl::ArrangeOverride({ size.Width, height });
        return size;
    }

    void AppBar::paint(Surface& surface, Rect const& rect, double opacity)
    {
        if (IsOpen() && !IsSticky() && LightDismissOverlayMode() == Controls::LightDismissOverlayMode::On && XamlRoot())
        {
            auto boundsInRoot = absolute();
            auto extent = XamlRoot().Size();
            surface.fill({ -boundsInRoot.X, -boundsInRoot.Y, extent.Width, extent.Height },
                Media::SolidColorBrush({ 80, 0, 0, 0 }), opacity);
        }
        ContentControl::paint(surface, rect, opacity);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AutomationPeer::Object AppBarAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Toggle || pattern == Pattern::ExpandCollapse ||
            (pattern == Pattern::Window && Owner() && Owner().as<Controls::AppBar>().IsOpen()))
            return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Automation::ExpandCollapseState AppBarAutomationPeer::ExpandCollapseState()
    {
        return Owner().as<Controls::AppBar>().IsOpen() ? Automation::ExpandCollapseState::Expanded :
            Automation::ExpandCollapseState::Collapsed;
    }

    Automation::ToggleState AppBarAutomationPeer::ToggleState()
    {
        return Owner().as<Controls::AppBar>().IsOpen() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void AppBarAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        auto bar = Owner().as<Controls::AppBar>();
        bar.IsOpen(!bar.IsOpen());
    }

    void AppBarAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::AppBar>().IsOpen(true);
    }

    void AppBarAutomationPeer::Collapse()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::AppBar>().IsOpen(false);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

    Object Control::initial(Property const& key)
    {
        if (&key == &IsEnabledDescriptor || &key == &IsTabStopDescriptor) return box_value(true);
        return FrameworkElement::initial(key);
    }

    void Control::template_child(Visual const& value)
    {
        auto old = visual.get();
        if (old == value) return;
        if (value) validate_child(value);
        visual.set(value);
        if (old) orphan(old);
        if (value)
        {
            if (auto fe = value.try_as<Element>(); fe && Template())
                get_self<FrameworkElement>(fe)->scopeRoot = true;
            adopt(value);
        }
    }

    void Control::template_binding(Element const& target, Identifier const& dp, Identifier const& source)
    {
        auto apply = [weak = make_weak(target), dp](Xaml::DependencyObject const& owner, Identifier const& key)
        {
            if (auto child = weak.get())
                get_self<FrameworkElement>(child)->update(descriptor(dp), Source::Template, owner.GetValue(key));
        };
        apply(element(), source);
        templateTokens.emplace_back(source, RegisterPropertyChangedCallback(source, apply));
    }

    void Control::clear_template_bindings()
    {
        for (auto const& [property, token] : templateTokens) UnregisterPropertyChangedCallback(property, token);
        templateTokens.clear();
    }

    bool Control::ApplyTemplate()
    {
        FrameworkElement::prepare();
        if (applied) return false;
        auto blueprint = Template();
        auto build = blueprint ? get_self<ControlTemplate>(blueprint)->build : nullptr;
        applied = true;
        try
        {
            auto value = build ? build(self().as<Controls::Control>()) : default_content();
            template_child(value);
            overridable().OnApplyTemplate();
            update_state(false);
            return !!value;
        }
        catch (...)
        {
            clear_template_bindings();
            template_child(nullptr);
            applied = false;
            throw;
        }
    }

    Xaml::DependencyObject Control::GetTemplateChild(hstring const& name)
    {
        auto fe = visual.get().try_as<Xaml::FrameworkElement>();
        return fe ? fe.FindName(name).try_as<Xaml::DependencyObject>() : nullptr;
    }

    void Control::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key == &TemplateDescriptor)
        {
            clear_template_bindings();
            template_child(nullptr);
            applied = false;
        }
        if (&key == &IsEnabledDescriptor)
        {
            if (!IsEnabled() && host()) host()->leaving(self());
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::AutomationElementIdentifiers::IsEnabledProperty(), old, next);
            raise<Xaml::DependencyPropertyChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Control.IsEnabledChanged",
                self(), make<Xaml::implementation::DependencyPropertyChangedEventArgs>(IsEnabledProperty(), old, next));
        }
    }

    void UserControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ContentDescriptor) template_child(Content());
    }

    void ContentControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ContentDescriptor)
        {
            if (applied && !Template()) template_child(default_content());
            overridable().OnContentChanged(old, next);
        }
        if (&key == &ContentTemplateDescriptor)
            overridable().OnContentTemplateChanged(old.try_as<DataTemplate>(), next.try_as<DataTemplate>());
        if (&key == &ContentTemplateSelectorDescriptor)
            overridable().OnContentTemplateSelectorChanged(old.try_as<DataTemplateSelector>(), next.try_as<DataTemplateSelector>());
    }

    void Control::on_key(Input::KeyRoutedEventArgs const& e, bool down, bool preview)
    {
        if (preview)
        {
            if (down) overridable().OnPreviewKeyDown(e);
            else overridable().OnPreviewKeyUp(e);
        }
        else if (down) overridable().OnKeyDown(e);
        else overridable().OnKeyUp(e);
    }

    void Control::on_focus(Xaml::RoutedEventArgs const& e, bool got)
    {
        if (got) overridable().OnGotFocus(e);
        else overridable().OnLostFocus(e);
    }

    void Control::on_pointer(Input::PointerRoutedEventArgs const& e, PointerAction action)
    {
        switch (action)
        {
        case PointerAction::Enter: overridable().OnPointerEntered(e); break;
        case PointerAction::Exit: overridable().OnPointerExited(e); break;
        case PointerAction::Down: overridable().OnPointerPressed(e); break;
        case PointerAction::Move: overridable().OnPointerMoved(e); break;
        case PointerAction::Up: overridable().OnPointerReleased(e); break;
        case PointerAction::Cancel: overridable().OnPointerCanceled(e); break;
        case PointerAction::Wheel: overridable().OnPointerWheelChanged(e); break;
        case PointerAction::Lost: overridable().OnPointerCaptureLost(e); break;
        }
    }

    void Button::clicked() { if (auto flyout = Flyout()) flyout.ShowAt(element()); }
    Button::Peer Button::OnCreateAutomationPeer()
    {
        return Automation::Peers::ButtonAutomationPeer(self().as<Controls::Button>());
    }

    NavigationView::Peer NavigationView::OnCreateAutomationPeer()
    {
        return Automation::Peers::NavigationViewAutomationPeer(self().as<Controls::NavigationView>());
    }

    using Items = Collections::IVector<Object>;
    using Menu = ObjectVector<Object>;

    void NavigationViewItem::update_state(bool transitions)
    {
        auto owner = visual_parent().try_as<Controls::NavigationView>();
        auto top = owner && owner.PaneDisplayMode() == NavigationViewPaneDisplayMode::Top;
        Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(),
            top ? L"OnTopNavigationPrimary" : L"OnLeftNavigation", transitions);
    }

    Object NavigationViewItem::initial(Property const& key)
    {
        if (&key != &MenuItemsDescriptor) return NavigationViewItemBase::initial(key);
        if (!menu.get()) menu.set(make<Menu>());
        return menu.get();
    }

    Object NavigationView::initial(Property const& key)
    {
        if (&key != &MenuItemsDescriptor && &key != &FooterMenuItemsDescriptor) return ContentControl::initial(key);
        auto& list = &key == &MenuItemsDescriptor ? menu : footer;
        if (!list.get())
        {
            auto items = make_self<Menu>();
            items->validate = [weak = get_weak()](auto const& old, auto const& next)
            {
                if (auto owner = weak.get())
                {
                    std::set<Visual> seen;
                    for (auto& item : next)
                    {
                        if (auto child = item.template try_as<Controls::NavigationViewItemBase>())
                        {
                            if (!seen.insert(child).second) throw hresult_invalid_argument();
                            if (std::find(old.begin(), old.end(), item) == old.end()) owner->validate_child(child);
                        }
                    }
                }
            };
            items->changed = [weak = get_weak()](auto const& old, auto const& next)
            {
                if (auto owner = weak.get())
                {
                    for (auto& item : old)
                        if (std::find(next.begin(), next.end(), item) == next.end())
                        {
                            if (auto child = item.template try_as<Controls::NavigationViewItemBase>()) owner->orphan(child);
                            if (owner->SelectedItem() == item) owner->SelectedItem(nullptr);
                        }
                    for (auto& item : next)
                        if (std::find(old.begin(), old.end(), item) == old.end())
                            if (auto child = item.template try_as<Controls::NavigationViewItemBase>()) owner->adopt(child);
                }
            };
            list.set(items.as<Items>());
        }
        return list.get();
    }

    Visuals NavigationView::children()
    {
        auto result = ContentControl::children();
        for (auto const& list : { menu.get(), footer.get() })
            if (list) for (auto const& item : list)
                if (auto child = item.try_as<Controls::NavigationViewItemBase>()) result.push_back(child);
        return result;
    }

    void NavigationView::update_display_mode(float width)
    {
        using Mode = NavigationViewDisplayMode;
        using Pane = NavigationViewPaneDisplayMode;
        auto previous = DisplayMode();
        auto pane = PaneDisplayMode();
        auto mode = Mode::Minimal;
        if (pane == Pane::Left) mode = Mode::Expanded;
        if (pane == Pane::LeftCompact) mode = Mode::Compact;
        if (pane == Pane::Auto)
        {
            if (width >= ExpandedModeThresholdWidth()) mode = Mode::Expanded;
            else if (width <= 0 || width >= CompactModeThresholdWidth()) mode = Mode::Compact;
        }
        if (!modeDirty && previous == mode) return;
        modeDirty = false;
        bool first = !std::exchange(initialized, true);
        update(DisplayModeDescriptor, Source::Inherited, box_value(mode));
        using Args = Controls::NavigationViewDisplayModeChangedEventArgs;
        raise<TypedEventHandler<Controls::NavigationView, Args>>(
            L"Microsoft.UI.Xaml.Controls.NavigationView.DisplayModeChanged",
            self().as<Controls::NavigationView>(), make<NavigationViewDisplayModeChangedEventArgs>(mode));
        if (modeDirty) return;
        auto open = IsPaneOpen();
        if (mode == Mode::Expanded && IsPaneVisible() && !forceClosed) open = true;
        if (mode == Mode::Minimal || (mode == Mode::Compact && (first || previous == Mode::Expanded))) open = false;
        if (IsPaneOpen() != open)
        {
            adapting = true;
            try { IsPaneOpen(open); }
            catch (...) { adapting = false; throw; }
            adapting = false;
        }
    }

    float NavigationView::item_height()
    {
        auto minimum = resource(L"NavigationViewItemOnLeftMinHeight");
        auto margin = resource(L"NavigationViewItemButtonMargin");
        auto spacing = margin ? unbox_value<Thickness>(*margin) : Thickness{ 4, 2, 4, 2 };
        return float((minimum ? unbox_value<double>(*minimum) : 36.) + spacing.Top + spacing.Bottom);
    }

    Size NavigationView::MeasureOverride(Size const& size)
    {
        Size result{};
        for (auto const& child : children())
        {
            child.Measure(size);
            result.Width = std::max(result.Width, child.DesiredSize().Width);
            result.Height += child.DesiredSize().Height;
        }
        return result;
    }

    Size NavigationView::ArrangeOverride(Size const& size)
    {
        update_display_mode(size.Width);
        auto hidden = !IsPaneVisible() || (!IsPaneOpen() && DisplayMode() == NavigationViewDisplayMode::Minimal);
        auto width = hidden ? 0.f : std::min(size.Width, float(IsPaneOpen() ? OpenPaneLength() : CompactPaneLength()));
        auto inset = DisplayMode() == NavigationViewDisplayMode::Expanded ? width :
            std::min(width, float(CompactPaneLength()));
        auto minimum = item_height();
        float top{};
        auto items = children();
        for (auto& child : items)
        {
            if (child == visual.get())
                child.Arrange({ inset, 0, size.Width - inset, size.Height });
            else
            {
                auto height = hidden ? 0.f : std::max(minimum, child.DesiredSize().Height);
                child.Arrange({ 0, top, width, height });
                top += height;
            }
        }
        return size;
    }

    Xaml::DependencyObject NavigationView::ContainerFromMenuItem(Object const& item)
    {
        return item.try_as<Controls::NavigationViewItemBase>();
    }

    Object NavigationView::MenuItemFromContainer(Xaml::DependencyObject const& value)
    {
        return value.try_as<Controls::NavigationViewItemBase>();
    }

    void NavigationView::replaced(Property const& key, Object const& old, Object const& next)
    {
        ContentControl::replaced(key, old, next);
        auto sender = self().as<Controls::NavigationView>();
        if (&key == &PaneDisplayModeDescriptor)
        {
            modeDirty = true;
            // Switching pane presenters releases focus on the outgoing item.
            if (auto owner = host())
                if (auto item = owner->focused.get(); item && item.try_as<Controls::NavigationViewItemBase>() &&
                    node(item).visual_parent() == sender) owner->focus(nullptr, Xaml::FocusState::Unfocused);
        }
        if (&key == &SelectedItemDescriptor)
        {
            if (auto before = old.try_as<Controls::NavigationViewItemBase>()) before.IsSelected(false);
            auto container = ContainerFromMenuItem(next).try_as<Controls::NavigationViewItemBase>();
            if (container) container.IsSelected(true);
            auto args = make_self<NavigationViewSelectionChangedEventArgs>();
            args->item.set(next);
            args->container.set(container);
            args->settings = next && next == SettingsItem();
            using Arg = Controls::NavigationViewSelectionChangedEventArgs;
            raise<TypedEventHandler<Controls::NavigationView, Arg>>(
                L"Microsoft.UI.Xaml.Controls.NavigationView.SelectionChanged", sender, args.as<Arg>());
            if (auto item = next.try_as<Controls::NavigationViewItem>(); item && SelectedItem() == next &&
                IsPaneOpen() && DisplayMode() != NavigationViewDisplayMode::Expanded &&
                !item.HasUnrealizedChildren() && !item.MenuItems().Size()) IsPaneOpen(false);
        }
        if (&key == &IsPaneOpenDescriptor)
        {
            if (!adapting) forceClosed = !IsPaneOpen();
            using Handler = TypedEventHandler<Controls::NavigationView, Object>;
            if (IsPaneOpen())
            {
                raise<Handler>(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneOpening", sender, Object{ nullptr });
                raise<Handler>(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneOpened", sender, Object{ nullptr });
            }
            else raise<Handler>(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneClosed", sender, Object{ nullptr });
        }
    }

    void NavigationView::select(Object const& value, bool invoked)
    {
        auto item = value.try_as<Controls::NavigationViewItem>();
        if (invoked)
        {
            auto args = make_self<NavigationViewItemInvokedEventArgs>();
            args->item.set(item ? item.Content() : value);
            args->container.set(value.try_as<Controls::NavigationViewItemBase>());
            args->settings = value && value == SettingsItem();
            using Arg = Controls::NavigationViewItemInvokedEventArgs;
            raise<TypedEventHandler<Controls::NavigationView, Arg>>(
                L"Microsoft.UI.Xaml.Controls.NavigationView.ItemInvoked", self().as<Controls::NavigationView>(), args.as<Arg>());
        }
        if (!item || !invoked || item.SelectsOnInvoked()) SelectedItem(value);
    }

    void NavigationView::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        if (SelectionFollowsFocus() != NavigationViewSelectionFollowsFocus::Enabled) return;
        auto item = args.OriginalSource().try_as<Controls::NavigationViewItem>();
        if (item && item.SelectsOnInvoked() && !item.IsSelected() && node(item).visual_parent() == self())
            select(item, true);
    }

    void NavigationView::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        auto key = e.Key();
        auto item = e.OriginalSource().try_as<Controls::NavigationViewItem>();
        auto list = MenuItems();
        uint32_t index{};
        if (item)
        {
            if (!list.IndexOf(item, index))
            {
                list = FooterMenuItems();
                if (!list.IndexOf(item, index)) return;
            }
        }
        else
        {
            if (e.OriginalSource() != self() || !list.Size()) return;
            if (!list.IndexOf(SelectedItem(), index)) index = 0;
        }

        if (key == Key::Enter || key == Key::Space || e.OriginalKey() == Key::GamepadA)
        {
            if (e.KeyStatus().WasKeyDown || (key == Key::Space && e.KeyStatus().IsMenuKeyDown)) return;
            e.Handled(true);
            select(list.GetAt(index), true);
            return;
        }

        if (key != Key::Down && key != Key::Up && key != Key::Home && key != Key::End) return;
        int step = key == Key::Down || key == Key::Home ? 1 : -1;
        int64_t start = key == Key::Home ? 0 : key == Key::End ? int64_t(list.Size()) - 1 : int64_t(index) + step;
        for (auto i = start; i >= 0 && i < list.Size(); i += step)
        {
            auto next = list.GetAt(uint32_t(i)).try_as<Controls::NavigationViewItem>();
            if (!next || !next.IsTabStop()) continue;
            if (next.Focus(Xaml::FocusState::Keyboard))
            {
                e.Handled(true);
                break;
            }
        }
    }

    void NavigationView::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (auto item = e.OriginalSource().try_as<Controls::NavigationViewItemBase>())
        {
            select(item, true);
            e.Handled(true);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;
    using Handler = winrt::Windows::Foundation::EventHandler<Object>;

    void FlyoutBase::ShowAt(Xaml::FrameworkElement const& value)
    {
        if (!value) throw hresult_invalid_argument();
        if (IsOpen()) return;
        root = value.XamlRoot();
        auto sender = get_strong().as<Object>();
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Opening", sender, Object{ nullptr });
        update(IsOpenDescriptor, Source::Inherited, box_value(true));
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Opened", sender, Object{ nullptr });
    }

    void FlyoutBase::Hide()
    {
        if (!IsOpen()) return;
        update(IsOpenDescriptor, Source::Inherited, box_value(false));
        root = {};
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Closed", get_strong().as<Object>(), Object{ nullptr });
    }

    ButtonBase::~ButtonBase()
    {
        try { if (auto cmd = subscribed.get()) cmd.CanExecuteChanged(command_token); }
        catch (hresult_error const&) { /* The command has disconnected. */ }
    }

    void ButtonBase::replaced(Property const& key, Object const& old, Object const& next)
    {
        ContentControl::replaced(key, old, next);
        if (applied && Template() && (&key == &IsPressedDescriptor || &key == &IsPointerOverDescriptor || &key == &IsEnabledDescriptor))
        {
            auto queue = DispatcherQueue();
            if (!queue || !queue.TryEnqueue([weak = get_weak()]
                {
                    if (auto button = weak.get(); button && button->applied) button->update_state(true);
                })) update_state(true);
        }
        if (&key == &CommandDescriptor)
        {
            if (auto cmd = old.try_as<Input::ICommand>()) cmd.CanExecuteChanged(command_token);
            subscribed = {};
            if (auto cmd = Command())
            {
                command_token = cmd.CanExecuteChanged([weak = get_weak()](auto&, auto&)
                {
                    if (auto pin = weak.get()) pin->refresh_command();
                });
                subscribed = cmd;
            }
        }
        if (&key == &CommandDescriptor || &key == &CommandParameterDescriptor) refresh_command();
    }

    void ButtonBase::update_state(bool transitions)
    {
        if (!Template()) return;
        auto state = !IsEnabled() ? L"Disabled" : IsPressed() ? L"Pressed" : IsPointerOver() ? L"PointerOver" : L"Normal";
        Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), state, transitions);
    }

    void ButtonBase::refresh_command()
    {
        auto cmd = Command();
        if (cmd && !cmd.CanExecute(CommandParameter())) update(IsEnabledDescriptor, Source::Coercion, box_value(false));
        else update(IsEnabledDescriptor, Source::Coercion, std::nullopt);
    }

    void ButtonBase::pressed(bool value) { update(IsPressedDescriptor, Source::Inherited, box_value(value)); }
    void ButtonBase::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        update(IsPointerOverDescriptor, Source::Inherited, box_value(true));
        if (ClickMode() == Controls::ClickMode::Hover) { pressed(true); invoke(); }
    }
    void ButtonBase::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        update(IsPointerOverDescriptor, Source::Inherited, box_value(false));
        if (pressedKey == Key::None) pressed(false);
    }
    void ButtonBase::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (!enabled() || ClickMode() == Controls::ClickMode::Hover) return;
        e.Handled(true);
        Focus(Xaml::FocusState::Pointer);
        if (!CapturePointer(e.Pointer())) return;
        pressed(true);
        if (ClickMode() == Controls::ClickMode::Press) invoke();
    }
    void ButtonBase::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (!IsPressed() || ClickMode() == Controls::ClickMode::Hover) return;
        e.Handled(true);
        pressed(false);
        if (ClickMode() == Controls::ClickMode::Release) invoke();
    }
    void ButtonBase::OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) { if (pressedKey == Key::None) pressed(false); }
    void ButtonBase::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        if (FocusState() != Xaml::FocusState::Unfocused) return;
        pressedKey = Key::None;
        pressed(false);
    }

    void ButtonBase::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (!enabled() || ClickMode() == Controls::ClickMode::Hover) return;
        auto key = e.Key();
        if (key != Key::Space && key != Key::Enter) return;
        e.Handled(true);
        if (pressedKey != Key::None) return;
        pressedKey = key;
        pressed(true);
        if (ClickMode() == Controls::ClickMode::Press) invoke();
    }

    void ButtonBase::OnKeyUp(Input::KeyRoutedEventArgs const& e)
    {
        if (pressedKey == Key::None || e.Key() != pressedKey) return;
        e.Handled(true);
        pressedKey = Key::None;
        // Click and command handlers still observe the pressed state on release.
        try { if (IsPressed() && ClickMode() == Controls::ClickMode::Release) invoke(); }
        catch (...) { pressed(false); throw; }
        if (pressedKey == Key::None) pressed(false);
    }

    void ButtonBase::invoke()
    {
        if (!enabled()) return;
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.ButtonBase.Click",
            self(), args.as<Xaml::RoutedEventArgs>());
        if (auto cmd = Command(); cmd && cmd.CanExecute(CommandParameter())) cmd.Execute(CommandParameter());
        clicked();
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::InvokePatternOnInvoked);
    }

    Object ToggleButton::initial(Property const& key)
    {
        if (&key == &IsCheckedDescriptor) return box_value(false);
        return ButtonBase::initial(key);
    }

    void ToggleButton::OnToggle()
    {
        auto current = IsChecked();
        if (current && current.Value() && IsThreeState()) IsChecked(nullptr);
        else IsChecked(current && !current.Value());
    }

    void ToggleButton::invoke()
    {
        if (!enabled()) return;
        overridable().OnToggle();
        ButtonBase::invoke();
    }

    void ToggleButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        ButtonBase::replaced(key, old, next);
        if (&key != &IsCheckedDescriptor) return;
        auto value = IsChecked();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(!value ? L"Microsoft.UI.Xaml.Controls.Primitives.ToggleButton.Indeterminate" :
            value.Value() ? L"Microsoft.UI.Xaml.Controls.Primitives.ToggleButton.Checked" :
            L"Microsoft.UI.Xaml.Controls.Primitives.ToggleButton.Unchecked", self(), args.as<Xaml::RoutedEventArgs>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ToggleButton::Peer ToggleButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleButtonAutomationPeer(self().as<Primitives::ToggleButton>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NavigationViewItem::Peer NavigationViewItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::NavigationViewItemAutomationPeer(self().as<Controls::NavigationViewItem>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;

    AutomationPeer::Object ButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Invoke ? get_strong().as<Object>() : nullptr;
    }

    void ButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    AutomationPeer::Object ToggleButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Toggle ? get_strong().as<Object>() : nullptr;
    }

    Automation::ToggleState ToggleButtonAutomationPeer::ToggleState()
    {
        auto checked = Owner().as<Controls::Primitives::ToggleButton>().IsChecked();
        return !checked ? Automation::ToggleState::Indeterminate :
            checked.Value() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleButtonAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    struct Selection : implements<Selection, Automation::Provider::ISelectionProvider>
    {
        explicit Selection(Controls::NavigationView const& view) : owner(view) {}
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return false; }
        com_array<Automation::Provider::IRawElementProviderSimple> GetSelection()
        {
            auto view = owner.get();
            if (!view) throw hresult_error(HRESULT(0x80040201));
            auto item = view.SelectedItem().try_as<Xaml::UIElement>();
            if (!item) return {};
            auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(item);
            if (!peer) return {};
            return { get_self<AutomationPeer>(peer)->ProviderFromPeer(peer) };
        }
        weak_ref<Controls::NavigationView> owner;
    };

    struct SelectionItem : implements<SelectionItem, Automation::Provider::ISelectionItemProvider>
    {
        explicit SelectionItem(Controls::NavigationViewItem const& item) : owner(item) {}
        auto target()
        {
            auto item = owner.get();
            auto view = item ? Node::node(item).visual_parent().try_as<Controls::NavigationView>() : nullptr;
            if (!view) throw hresult_error(HRESULT(0x80040201));
            return std::pair{ view, item };
        }
        bool IsSelected() { return target().second.IsSelected(); }
        Automation::Provider::IRawElementProviderSimple SelectionContainer()
        {
            auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(target().first);
            return get_self<AutomationPeer>(peer)->ProviderFromPeer(peer);
        }
        void Select()
        {
            auto [view, item] = target();
            if (!view.IsEnabled() || !item.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            // Selecting from UIA goes through the same invocation path as a click.
            get_self<Controls::implementation::NavigationView>(view)->select(item, true);
        }
        void AddToSelection() { Select(); }
        void RemoveFromSelection()
        {
            auto [view, item] = target();
            if (view.SelectedItem() == item) view.SelectedItem(nullptr);
        }
        weak_ref<Controls::NavigationViewItem> owner;
    };

    AutomationPeer::Object NavigationViewAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Selection && Owner()) return make<Selection>(Owner().as<Controls::NavigationView>());
        return nullptr;
    }

    AutomationPeer::Object NavigationViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (!Owner()) return nullptr;
        if (pattern == Pattern::SelectionItem)
            return make<SelectionItem>(Owner().as<Controls::NavigationViewItem>());
        if (pattern == Pattern::ExpandCollapse && ExpandCollapseState() != Automation::ExpandCollapseState::LeafNode)
            return get_strong().as<Object>();
        return nullptr;
    }

    Automation::ExpandCollapseState NavigationViewItemAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().as<Controls::NavigationViewItem>();
        if (!item.HasUnrealizedChildren() && !item.MenuItems().Size()) return Automation::ExpandCollapseState::LeafNode;
        return item.IsExpanded() ? Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void NavigationViewItemAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::NavigationViewItem>().IsExpanded(true);
    }

    void NavigationViewItemAutomationPeer::Collapse()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::NavigationViewItem>().IsExpanded(false);
    }
}

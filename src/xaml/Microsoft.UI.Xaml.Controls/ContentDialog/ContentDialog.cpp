// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_CONTENTDIALOGINPUT)
    void ContentDialog::focus_initial()
    {
        auto focus = [&](Visual const& target)
        {
            return target && target.XamlRoot() == XamlRoot() && target.Visibility() == Xaml::Visibility::Visible &&
                target.Focus(Xaml::FocusState::Programmatic);
        };
        auto focus_first = [&](Visual const& scope)
        {
            return scope && focus(Input::FocusManager::FindFirstFocusableElement(scope).try_as<Visual>());
        };
        if (focus_first(body.get()) || !visible) return;
        if (focus(button(DefaultButton())) || !visible) return;
        if (focus_first(commands.get()) || !visible) return;
        if (!focus_first(layout.get()) && visible) focus(layout.get());
    }

    bool ContentDialog::handle_key(Key key, Modifiers)
    {
        if (!visible || !opened || finishing) return false;
        const bool dismiss = key == Key::Escape || key == Key::GamepadB || key == Key::GoBack;
        if (!dismiss && key != Key::Enter) return false;
        auto action = button(dismiss ? ButtonKind::Close : DefaultButton());
        if (action && action.IsEnabled() && action.Visibility() == Xaml::Visibility::Visible &&
            (!dismiss || !CloseButtonText().empty()))
        {
            node(action).invoke();
            return true;
        }
        if (dismiss) Hide();
        return dismiss;
    }

    void ContentDialog::accelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        if (!visible || processingKeys || args.Handled()) return;
        auto root = layout.get();
        if (!root) return;
        processingKeys = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ processingKeys };
        root.TryInvokeKeyboardAccelerator(args);
        // Prevent global accelerators behind a modal dialog from consuming
        // text destined for the focused editor.
        if (!args.Handled() && args.Key() != Key::Escape && args.Key() != Key::Enter)
        {
            get_self<Input::implementation::ProcessKeyboardAcceleratorEventArgs>(args)->handledShouldNotImpedeTextInput = true;
            args.Handled(true);
        }
    }
#elif defined(WINUI_XAML_FROM_CONTENTDIALOGTEMPLATE)
    ContentDialog::ContentDialog()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::ContentDialog>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
        initialize(CornerRadiusDescriptor, box_value(Xaml::CornerRadius{ 8, 8, 8, 8 }));
        auto automationChanged = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto dialog = weak.get()) dialog->update_automation();
        };
        RegisterPropertyChangedCallback(AP::NameProperty(), automationChanged);
        RegisterPropertyChangedCallback(AP::AutomationIdProperty(), automationChanged);
    }

    void ContentDialog::update_brushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"ContentDialogForeground", { 228, 0, 0, 0 }, { 255, 255, 255, 255 });
        brushes.set(BackgroundDescriptor, L"ContentDialogBackground", { 255, 243, 243, 243 }, { 255, 32, 32, 32 });
        brushes.set(BorderBrushDescriptor, L"ContentDialogBorderBrush", { 15, 0, 0, 0 }, { 51, 0, 0, 0 });
    }

    ContentDialog::Visual ContentDialog::default_content()
    {
        update_brushes();
        auto number = [&](hstring const& name, double fallback)
        {
            auto value = resource(name);
            return value ? unbox_value_or<double>(*value, fallback) : fallback;
        };

        Controls::Border outer, card;
        outer.Name(L"Container");
        get_self<Xaml::implementation::FrameworkElement>(outer.as<Element>())->scopeRoot = true;
        Controls::Grid root;
        root.Name(L"LayoutRoot");
        outer.Child(root);
        card.Name(L"BackgroundElement");
        card.MinWidth(number(L"ContentDialogMinWidth", 320));
        card.MaxWidth(number(L"ContentDialogMaxWidth", 548));
        card.MinHeight(number(L"ContentDialogMinHeight", 184));
        card.MaxHeight(number(L"ContentDialogMaxHeight", 756));
        card.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        card.VerticalAlignment(Xaml::VerticalAlignment::Center);
        card.TabFocusNavigation(Input::KeyboardNavigationMode::Cycle);
        template_binding(card, Controls::Border::BackgroundProperty(), BackgroundProperty());
        template_binding(card, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(card, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(card, Controls::Border::CornerRadiusProperty(), CornerRadiusProperty());
        root.Children().Append(card);

        Controls::Grid surface;
        card.Child(surface);
        for (auto unit : { GridUnitType::Star, GridUnitType::Auto })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            surface.RowDefinitions().Append(row);
        }
        Controls::ScrollViewer viewer;
        viewer.Name(L"ContentScrollViewer");
        viewer.IsTabStop(false);
        viewer.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
        viewer.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
        viewer.ZoomMode(Controls::ZoomMode::Disabled);
        Controls::StackPanel panel;
        panel.Margin({ 24, 24, 24, 24 });
        Controls::ContentControl heading;
        heading.Name(L"Title");
        heading.IsTabStop(false);
        heading.FontSize(20);
        heading.Margin({ 0, 0, 0, 12 });
        template_binding(heading, ForegroundProperty(), ForegroundProperty());
        template_binding(heading, ContentTemplateProperty(), TitleTemplateProperty());
        template_binding(heading, ContentProperty(), TitleProperty());
        panel.Children().Append(heading);
        Controls::ContentPresenter presenter;
        presenter.Name(L"Content");
        presenter.TextWrapping(Xaml::TextWrapping::Wrap);
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        template_binding(presenter, Controls::ContentPresenter::ForegroundProperty(), ForegroundProperty());
        template_binding(presenter, Controls::ContentPresenter::PaddingProperty(), PaddingProperty());
        panel.Children().Append(presenter);
        viewer.Content(panel);
        surface.Children().Append(viewer);

        Controls::Grid buttons;
        buttons.Name(L"CommandSpace");
        buttons.Padding({ 24, 0, 24, 24 });
        buttons.ColumnSpacing(8);
        Controls::Grid::SetRow(buttons, 1);
        surface.Children().Append(buttons);
        Identifier texts[]{ PrimaryButtonTextProperty(), SecondaryButtonTextProperty(), CloseButtonTextProperty() };
        Identifier styles[]{ PrimaryButtonStyleProperty(), SecondaryButtonStyleProperty(), CloseButtonStyleProperty() };
        for (int i = 0; i < 3; ++i)
        {
            Controls::Button action;
            action.Name(names[i]);
            action.MinHeight(32);
            action.HorizontalAlignment(Xaml::HorizontalAlignment::Stretch);
            action.HorizontalContentAlignment(Xaml::HorizontalAlignment::Center);
            template_binding(action, ContentProperty(), texts[i]);
            template_binding(action, StyleProperty(), styles[i]);
            if (i < 2) template_binding(action, IsEnabledProperty(), i ? IsSecondaryButtonEnabledProperty() : IsPrimaryButtonEnabledProperty());
            buttons.Children().Append(action);
        }
        return outer;
    }

    void ContentDialog::OnApplyTemplate()
    {
        ContentControl::OnApplyTemplate();
        container = GetTemplateChild(L"Container").try_as<Controls::Border>();
        auto root = GetTemplateChild(L"LayoutRoot").try_as<Element>();
        if (!root) root = visual.get().try_as<Element>();
        layout = root;
        background = GetTemplateChild(L"BackgroundElement").try_as<Element>();
        title = GetTemplateChild(L"Title").try_as<Element>();
        body = GetTemplateChild(L"Content").try_as<Element>();
        commands = GetTemplateChild(L"CommandSpace").try_as<Controls::Grid>();
        for (int i = 0; i < 3; ++i)
        {
            auto& part = parts[i];
            part.click.revoke();
            auto action = GetTemplateChild(names[i]).try_as<ButtonPart>();
            part.button = action;
            if (!action) continue;
            auto kind = kinds[i];
            part.click = action.Click(auto_revoke, [weak = get_weak(), kind](auto const&, auto const&)
            {
                if (auto dialog = weak.get()) dialog->click(kind);
            });
            mux::runtime::commanding::update_bindings(action, nullptr, command(kind), nullptr);
        }
        keyDown.revoke();
        keyUp.revoke();
        processing.revoke();
        gotFocus.revoke();
        lostFocus.revoke();
        if (!root) return;
        keyDown = root.KeyDown(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
        {
            if (args.Handled() || args.OriginalKey() == Key::GamepadB) return;
            if (auto dialog = weak.get(); dialog && dialog->handle_key(args.Key(), Modifiers::None)) args.Handled(true);
        });
        keyUp = root.KeyUp(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
        {
            if (args.Handled() || args.OriginalKey() != Key::GamepadB) return;
            if (auto dialog = weak.get(); dialog && dialog->handle_key(Key::GamepadB, Modifiers::None)) args.Handled(true);
        });
        processing = root.ProcessKeyboardAccelerators(auto_revoke,
            [weak = get_weak()](auto const&, Input::ProcessKeyboardAcceleratorEventArgs const& args)
        {
            if (auto dialog = weak.get()) dialog->accelerators(args);
        });
        auto refresh = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto dialog = weak.get(); dialog && dialog->visible) dialog->update_buttons(true);
        };
        gotFocus = root.GotFocus(auto_revoke, refresh);
        lostFocus = root.LostFocus(auto_revoke, refresh);
    }

    ContentDialog::ButtonPart ContentDialog::button(ButtonKind kind)
    {
        auto index = int(kind) - 1;
        return index >= 0 && index < 3 ? parts[index].button.get() : nullptr;
    }

    Input::ICommand ContentDialog::command(ButtonKind kind)
    {
        if (kind == Kind::Primary) return PrimaryButtonCommand();
        if (kind == Kind::Secondary) return SecondaryButtonCommand();
        return CloseButtonCommand();
    }

    ContentDialog::Object ContentDialog::parameter(ButtonKind kind)
    {
        if (kind == Kind::Primary) return PrimaryButtonCommandParameter();
        if (kind == Kind::Secondary) return SecondaryButtonCommandParameter();
        return CloseButtonCommandParameter();
    }

    void ContentDialog::command_changed(ButtonKind kind, Object const& old, Object const& next)
    {
        auto property = kind == Kind::Primary ? PrimaryButtonTextProperty() :
            kind == Kind::Secondary ? SecondaryButtonTextProperty() : CloseButtonTextProperty();
        if (auto expression = GetBindingExpression(property); expression && old && expression.ParentBinding().Source() == old)
            ClearValue(property);
        if (auto source = next.try_as<Input::XamlUICommand>())
        {
            auto local = ReadLocalValue(property);
            if (!local || local == mux::runtime::unset_value() || unbox_value_or<hstring>(local, hstring{}).empty())
            {
                Data::Binding binding;
                binding.Source(source);
                binding.Path(Xaml::PropertyPath(L"Label"));
                binding.Mode(Data::BindingMode::OneWay);
                SetBinding(property, binding);
            }
        }
        if (auto action = button(kind)) mux::runtime::commanding::update_bindings(action, old, next, nullptr);
    }

    void ContentDialog::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor && ending && pending) finish(pending->result);
        // The built-in layout has a persistent presenter. Replacing the
        // entire template here would detach the buttons during a deferral.
        if (applied && !Template() && (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor ||
            &key == &ContentTemplateSelectorDescriptor))
        {
            Control::replaced(key, old, next);
            if (&key == &ContentDescriptor)
            {
                overridable().OnContentChanged(old, next);
                if (!Title()) update_automation();
            }
            else if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            else overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(),
                next.try_as<Controls::DataTemplateSelector>());
            return;
        }
        ContentControl::replaced(key, old, next);
        if (&key == &PrimaryButtonCommandDescriptor) command_changed(Kind::Primary, old, next);
        if (&key == &SecondaryButtonCommandDescriptor) command_changed(Kind::Secondary, old, next);
        if (&key == &CloseButtonCommandDescriptor) command_changed(Kind::Close, old, next);
        if (&key == &TitleDescriptor || (&key == &ContentDescriptor && !Title())) update_automation();
        if (auto layer = popup.get())
        {
            if (&key == &DataContextDescriptor && transplanted) layer.DataContext(next);
            if (&key == &FlowDirectionDescriptor) layer.FlowDirection(FlowDirection());
            if (&key == &ActualThemeDescriptor) layer.RequestedTheme(ActualTheme());
        }
        if (!applied) return;
        if (&key == &ActualThemeDescriptor && !Template()) update_brushes();
        if (&key == &TitleDescriptor || &key == &TitleTemplateDescriptor || &key == &FullSizeDesiredDescriptor ||
            &key == &PrimaryButtonTextDescriptor || &key == &SecondaryButtonTextDescriptor ||
            &key == &CloseButtonTextDescriptor || &key == &DefaultButtonDescriptor) update_state(true);
    }

    void ContentDialog::update_buttons(bool transitions)
    {
        bool show[]{ !PrimaryButtonText().empty(), !SecondaryButtonText().empty(), !CloseButtonText().empty() };
        int mask = int(show[0]) + 2 * int(show[1]) + 4 * int(show[2]);
        auto primary = DefaultButton();
        auto focus = host() ? host()->focused.get() : Visual{ nullptr };
        for (int i = 0; i < 3; ++i)
            if (focus && parts[i].button.get() == focus && kinds[i] != primary) primary = Kind::None;

        if (Template())
        {
            go_to_state(visibilityStates[mask], transitions);
            go_to_state(defaultStates[button(primary) ? int(primary) : 0], transitions);
            return;
        }
        auto space = commands.get();
        if (!space) return;
        space.Visibility(mask ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        int count = std::max(2, int(show[0]) + int(show[1]) + int(show[2]));
        auto columns = space.ColumnDefinitions();
        while (int(columns.Size()) > count) columns.RemoveAtEnd();
        while (int(columns.Size()) < count) columns.Append(Controls::ColumnDefinition{});
        int column = (mask == 1 || mask == 2 || mask == 4) ? 1 : 0;
        bool dark = ActualTheme() == Xaml::ElementTheme::Dark;
        using Color = winrt::Windows::UI::Color;
        for (int i = 0; i < 3; ++i)
        {
            auto action = parts[i].button.get();
            if (!action) continue;
            action.Visibility(show[i] ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            action.IsTabStop(visible && show[i]);
            if (show[i]) Controls::Grid::SetColumn(action, column++);
            if (action.Template() || action.Style()) continue;
            bool accent = primary == kinds[i];
            auto color = accent ? Color{ 255, 0, 95, 184 } : dark ? Color{ 255, 60, 60, 60 } : Color{ 255, 255, 255, 255 };
            node(action).update(BackgroundDescriptor, Source::Inherited, Media::SolidColorBrush(color));
            node(action).update(ForegroundDescriptor, Source::Inherited, Media::SolidColorBrush(
                accent || dark ? Color{ 255, 255, 255, 255 } : Color{ 228, 0, 0, 0 }));
        }
    }

    void ContentDialog::update_state(bool transitions)
    {
        if (!applied) return;
        if (auto heading = title.get()) heading.Visibility(Title() || TitleTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        update_buttons(transitions);
        auto state = !visible || ending ? L"DialogHidden" : inPlace ? L"DialogShowing" : L"DialogShowingWithoutSmokeLayer";
        if (!Template() || !go_to_state(state, transitions))
        {
            stateChanged.revoke();
            if (auto root = layout.get()) root.Visibility(visible && !ending ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (Template()) go_to_state(FullSizeDesired() ? L"FullDialogSizing" : L"DefaultDialogSizing", transitions);
        else if (auto card = background.get())
            card.VerticalAlignment(FullSizeDesired() ? Xaml::VerticalAlignment::Stretch : Xaml::VerticalAlignment::Center);
    }

    ContentDialog::Size ContentDialog::MeasureOverride(Size const& size)
    {
        return visible && !transplanted ? ContentControl::MeasureOverride(size) : Size{};
    }

    ContentDialog::Size ContentDialog::ArrangeOverride(Size const& size)
    {
        return visible && !transplanted ? ContentControl::ArrangeOverride(size) : Size{};
    }

    void ContentDialog::paint(Surface& surface, Rect const& area, double opacity)
    {
        // The template's BackgroundElement owns the chrome. Only the built-in
        // in-place presentation needs a smoke layer here.
        if (!visible || !inPlace || Template()) return;
        Media::Brush brush{ nullptr };
        if (auto value = resource(L"ContentDialogSmokeFill")) brush = value->try_as<Media::Brush>();
        if (!brush) brush = Media::SolidColorBrush(winrt::Windows::UI::Color{ 82, 0, 0, 0 });
        surface.fill(area, brush, opacity);
    }
#elif defined(WINUI_XAML_FROM_CONTENTDIALOGAUTOMATIONPEER)
    ContentDialog::Peer ContentDialog::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::ContentDialogAutomationPeer>(self().as<Controls::ContentDialog>()).as<Peer>();
    }

    hstring ContentDialog::automation_name()
    {
        using Properties = Automation::AutomationProperties;
        auto name = Properties::GetName(self());
        if (!name.empty()) return name;
        auto heading = Title();
        auto value = heading ? heading : Content();
        if (auto text = value.try_as<Controls::TextBlock>()) name = text.Text();
        else if (auto control = value.try_as<Controls::ContentControl>()) name = mux::runtime::item_text(control.Content());
        else name = mux::runtime::item_text(value);
        if (heading) return name;

        // Match Popup's content fallback: one line, at most twenty words.
        bool space = true;
        uint32_t end{}, words{};
        for (uint32_t i = 0; i < name.size(); ++i)
        {
            auto ch = name[i];
            if (ch == L'\n' || ch == L'\r') return hstring(name.c_str(), i) + L"...";
            if (std::iswspace(ch))
            {
                if (!space) end = i;
                space = true;
            }
            else if (space)
            {
                if (++words > 20) return hstring(name.c_str(), end) + L"...";
                space = false;
            }
        }
        return name;
    }

    void ContentDialog::update_automation()
    {
        using Properties = Automation::AutomationProperties;
        if (auto layer = popup.get())
        {
            Properties::SetName(layer, automation_name());
            Properties::SetAutomationId(layer, Properties::GetAutomationId(self()));
            Properties::SetIsDialog(layer, true);
        }
        if (auto current = peer.get()) current.InvalidatePeer();
    }

    void ContentDialog::announce(bool opening)
    {
        using Event = Automation::Peers::AutomationEvents;
        auto id = opening ? Event::WindowOpened : Event::WindowClosed;
        if (Peer::ListenerExists(id))
            Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()).RaiseAutomationEvent(id);
    }
#else
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogButtonClickEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogClosingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogClosedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.h"
#include "xaml/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"
#include "Controls.ContentDialogOpenedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Dialog = Controls::ContentDialog;
        using PopupImpl = Primitives::implementation::Popup;
        template<class Args> using DialogHandler = winrt::Windows::Foundation::TypedEventHandler<Dialog, Args>;

        // Include deferred opens and in-place dialogs, which do not yet (or
        // never will) have a visible entry in the root's popup collection.
        thread_local std::vector<weak_ref<Dialog>> dialogs;

        void forget(Dialog const& value)
        {
            std::erase_if(dialogs, [&](auto const& weak)
            {
                auto current = weak.get();
                return !current || current == value;
            });
        }
    }

    ContentDialog::Operation ContentDialog::ShowAsync(Placement placement)
    {
        tracking.check_thread();
        if (pending) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED);
        if (!host() || host()->closing) throw hresult_error(E_UNEXPECTED, L"Set XamlRoot before showing a ContentDialog.");
        auto parent = visual_parent();
        bool inlineDialog = placement == Placement::InPlace && (parent || self() == XamlRoot().Content());
        for (auto const& weak : dialogs)
        {
            auto other = weak.get();
            if (!other || other.XamlRoot() != XamlRoot()) continue;
            auto implementation = get_self<ContentDialog>(other);
            if (implementation->inPlace != inlineDialog) continue;
            if (!inlineDialog) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED);
            for (auto current = implementation->visual_parent(); current; current = node(current).visual_parent())
                if (current == parent) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED);
        }
        inPlace = inlineDialog;
        ownerRoot = XamlRoot();
        auto request = std::make_shared<Request>();
        dialogs.emplace_back(self().as<Dialog>());
        pending = request;
        try { return show(placement, request); }
        catch (...)
        {
            if (pending == request)
            {
                forget(self().as<Dialog>());
                pending.reset();
            }
            throw;
        }
    }

    ContentDialog::Operation ContentDialog::show(Placement placement, std::shared_ptr<Request> request)
    {
        auto lifetime = get_strong();
        auto cancel = co_await get_cancellation_token();
        try
        {
            auto queue = DispatcherQueue();
            auto thread = GetCurrentThreadId();
            auto weak = get_weak();
            auto token = std::weak_ptr(request);
            cancel.callback([weak, queue, thread, token]
            {
                auto stop = [weak, token]
                {
                    if (auto dialog = weak.get())
                        if (auto operation = token.lock(); operation && operation == dialog->pending)
                            dialog->finish(Result::None);
                };
                if (thread == GetCurrentThreadId()) stop();
                else if (queue) queue.TryEnqueue(stop);
            });
            auto start = [weak, token, placement]
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || operation != dialog->pending) return;
                try { dialog->open(placement); }
                catch (...)
                {
                    if (operation == dialog->pending) dialog->finish(Result::None, std::current_exception());
                }
            };
            // A popup template detached and reinserted in one dispatcher tick
            // cannot play its entrance transition.
            if (inPlace || !queue || !queue.TryEnqueue(start)) start();
        }
        catch (...)
        {
            if (pending == request) finish(Result::None, std::current_exception());
        }
        co_await Wait{ *request };
        if (cancel()) throw hresult_canceled();
        if (request->error) std::rethrow_exception(request->error);
        co_return request->result;
    }

    void ContentDialog::open(Placement placement)
    {
        auto request = pending;
        auto root = ownerRoot.get();
        if (!root || root != XamlRoot() || !host() || host()->closing) throw hresult_error(RO_E_CLOSED);
        previousFocus = host()->focused;
        ApplyTemplate();
        if (pending != request) return;
        visible = true;
        if (inPlace || DispatcherQueue()) watch_state(true);
        if (!inPlace)
        {
            Primitives::Popup layer;
            auto state = get_self<PopupImpl>(layer);
            state->dialog = self().as<Dialog>();
            state->dialogKey = [weak = get_weak()](Key key, Modifiers modifiers)
            {
                auto dialog = weak.get();
                return key != Key::GamepadB && dialog && dialog->handle_key(key, modifiers);
            };
            state->onDismissed = [weak = get_weak(), token = std::weak_ptr(request)]
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || operation != dialog->pending) return;
                auto root = dialog->ownerRoot.get();
                auto owner = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
                if (!owner || owner->closing) dialog->finish(Result::None);
                else dialog->close(Result::None);
            };
            popup.set(layer);
            layer.XamlRoot(root);
            layer.RequestedTheme(ActualTheme());
            layer.FlowDirection(FlowDirection());
#ifdef MUX_PRERELEASE
            layer.ShouldConstrainToRootBounds(placement != Placement::UnconstrainedPopup);
#endif
            if (visual_parent() || root.Content() == self()) transplant(layer);
            else layer.Child(self());
            if (pending != request) return;
            state->drawSmoke = !GetTemplateChild(L"SmokeLayerBackground");
            update_automation();
            update_state(false);
            if (pending != request) return;
            layer.IsOpen(true);
        }
        else update_state(true);
        if (!stateChanged && pending == request) finish_open();
    }

    bool ContentDialog::watch_state(bool entering)
    {
        auto scope = visual.get().try_as<Element>();
        if (!Template() || !scope) return false;
        hstring target = !entering ? L"DialogHidden" : inPlace ? L"DialogShowing" : L"DialogShowingWithoutSmokeLayer";
        for (auto const& group : Xaml::VisualStateManager::GetVisualStateGroups(scope))
        {
            if (group.Name() != L"DialogShowingStates" || (group.CurrentState() && group.CurrentState().Name() == target))
                continue;
            bool found{};
            for (auto const& state : group.States()) if (state.Name() == target) found = true;
            if (!found) continue;
            stateChanged = group.CurrentStateChanged(auto_revoke,
                [weak = get_weak(), token = std::weak_ptr(pending), target, entering](auto const&, Xaml::VisualStateChangedEventArgs const& args)
            {
                auto dialog = weak.get();
                auto request = token.lock();
                if (!dialog || !request || dialog->pending != request || !args.NewState() || args.NewState().Name() != target)
                    return;
                dialog->stateChanged.revoke();
                if (!entering) return dialog->finish(request->result);
                try { dialog->finish_open(); }
                catch (...)
                {
                    if (dialog->pending == request) dialog->finish(Result::None, std::current_exception());
                }
            });
            return true;
        }
        return false;
    }

    void ContentDialog::finish_open()
    {
        auto request = pending;
        if (!request || !visible || opened || finishing) return;
        InvalidateMeasure();
        UpdateLayout();
        if (pending != request) return;
        if (!inPlace || !Template()) animate(true, Result::None);
        focus_initial();
        if (pending != request) return;
        opened = true;
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Show, self());
        if (inPlace) announce(true);
        if (pending != request) return;
        raise<DialogHandler<Controls::ContentDialogOpenedEventArgs>>(L"Microsoft.UI.Xaml.Controls.ContentDialog.Opened",
            self().as<Dialog>(), make<ContentDialogOpenedEventArgs>());
    }

    void ContentDialog::transplant(Primitives::Popup const& layer)
    {
        auto outer = container.get();
        auto content = layout.get();
        if (!outer || !content || outer.Child() != content)
            throw hresult_error(E_FAIL, L"Popup placement requires the Container and LayoutRoot template parts.");

        // Keep template names resolvable by visual state setters after moving
        // LayoutRoot out of its declaring border.
        auto scope = get_self<Xaml::implementation::FrameworkElement>(outer.as<Element>());
        auto remember = [&](auto&& visit, Visual const& item) -> void
        {
            if (auto part = item.try_as<Element>())
            {
                if (part != content && get_self<Xaml::implementation::FrameworkElement>(part)->scopeRoot) return;
                if (!part.Name().empty())
                    scope->namedObjects[part.Name()] = [weak = make_weak(part)]() -> Object { return weak.get(); };
            }
            for (auto const& child : node(item).children()) visit(visit, child);
        };
        remember(remember, content);
        layer.DataContext(DataContext());
        transplanted = true;
        outer.Child(nullptr);
        layer.Child(content);
    }

    void ContentDialog::Hide()
    {
        tracking.check_thread();
        close(Result::None);
    }

    void ContentDialog::close(Result result)
    {
        if (!pending || closing || finishing) return;
        if (!opened) return finish(result);
        closing = true;
        auto request = pending;
        try
        {
            auto args = make_self<ContentDialogClosingEventArgs>(result,
                [weak = get_weak(), token = std::weak_ptr(request), result](bool canceled)
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || dialog->pending != operation) return;
                auto layer = dialog->popup.get();
                if (canceled && (dialog->inPlace || (layer && layer.IsOpen()))) dialog->closing = false;
                else dialog->begin_close(result);
            });
            raise<DialogHandler<Controls::ContentDialogClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.ContentDialog.Closing",
                self().as<Dialog>(), args.as<Controls::ContentDialogClosingEventArgs>());
            args->finish_dispatch();
        }
        catch (...)
        {
            if (pending == request) closing = false;
            throw;
        }
    }

    void ContentDialog::begin_close(Result result)
    {
        auto request = pending;
        request->result = result;
        ending = true;
        try
        {
            if (auto root = layout.get())
                node(root).update(IsHitTestVisibleDescriptor, Source::Coercion, box_value(false));
            if (pending != request) return;
            if (inPlace && Template())
            {
                if (watch_state(false) && go_to_state(L"DialogHidden", true)) return;
            }
            else if (animate(false, result)) return;
        }
        catch (...)
        {
            if (pending == request) finish(result, std::current_exception());
            return;
        }
        if (pending == request) finish(result);
    }

    bool ContentDialog::animate(bool entering, Result result)
    {
        auto card = background.get();
        if (!card || !host() || !host()->composition || host()->closing || !node(card).compositionVisual) return false;
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (!enabled) return false;
        auto view = node(card).compositionVisual;
        auto compositor = view.Compositor();
        auto batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        auto scale = compositor.CreateVector3KeyFrameAnimation();
        auto opacity = compositor.CreateScalarKeyFrameAnimation();
        auto easing = compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1.f });
        auto normal = card.Scale();
        Vector expanded{ normal.x * 1.05f, normal.y * 1.05f, normal.z };
        auto size = card.ActualSize();
        view.CenterPoint({ size.x / 2, size.y / 2, 0 });
        scale.Duration(std::chrono::milliseconds(entering ? 250 : 125));
        scale.InsertKeyFrame(0, entering ? expanded : normal);
        scale.InsertKeyFrame(1, entering ? normal : expanded, easing);
        opacity.Duration(std::chrono::milliseconds(entering ? 167 : 83));
        opacity.InsertKeyFrame(0, entering ? 0.f : float(card.Opacity()));
        opacity.InsertKeyFrame(1, entering ? float(card.Opacity()) : 0.f);
        view.StartAnimation(L"Scale", scale);
        view.StartAnimation(L"Opacity", opacity);
        if (!entering)
            batch.Completed([weak = get_weak(), token = std::weak_ptr(pending), result](auto const&, auto const&)
            {
                if (auto dialog = weak.get())
                    if (auto operation = token.lock(); operation && dialog->pending == operation) dialog->finish(result);
            });
        batch.End();
        return true;
    }

    void ContentDialog::click(ButtonKind kind)
    {
        if (!pending || !opened || clicking || closing || finishing) return;
        auto request = pending;
        clicking = true;
        try
        {
            auto args = make_self<ContentDialogButtonClickEventArgs>(
                [weak = get_weak(), token = std::weak_ptr(request), kind, cmd = command(kind), value = parameter(kind)](bool canceled)
            {
                auto dialog = weak.get();
                auto operation = token.lock();
                if (!dialog || !operation || dialog->pending != operation) return;
                dialog->clicking = false;
                if (canceled || dialog->closing || dialog->finishing) return;
                if (cmd) cmd.Execute(value);
                if (operation == dialog->pending)
                    dialog->close(kind == ButtonKind::Primary ? Result::Primary :
                        kind == ButtonKind::Secondary ? Result::Secondary : Result::None);
            });
            auto name = kind == ButtonKind::Primary ? L"Microsoft.UI.Xaml.Controls.ContentDialog.PrimaryButtonClick" :
                kind == ButtonKind::Secondary ? L"Microsoft.UI.Xaml.Controls.ContentDialog.SecondaryButtonClick" :
                L"Microsoft.UI.Xaml.Controls.ContentDialog.CloseButtonClick";
            raise<DialogHandler<Controls::ContentDialogButtonClickEventArgs>>(name, self().as<Dialog>(),
                args.as<Controls::ContentDialogButtonClickEventArgs>());
            args->finish_dispatch();
        }
        catch (...)
        {
            if (pending == request) clicking = false;
            throw;
        }
    }

    void ContentDialog::finish(Result result, std::exception_ptr error)
    {
        if (!pending || finishing) return;
        auto lifetime = get_strong();
        finishing = true;
        auto request = pending;
        auto value = self().as<Dialog>();
        auto root = ownerRoot.get();
        auto layer = popup.get();
        auto restore = transplanted ? layout.get() : Element{ nullptr };
        auto prior = previousFocus.get();
        stateChanged.revoke();
        forget(value);
        visible = false;
        auto attempt = [&](auto action)
        {
            try { action(); }
            catch (...) { if (!error) error = std::current_exception(); }
        };
        attempt([&] { update_state(false); });
        if (ending)
            if (auto rootElement = layout.get())
                attempt([&] { node(rootElement).update(IsHitTestVisibleDescriptor, Source::Coercion, std::nullopt); });
        if (auto card = background.get(); card && (!inPlace || !Template()))
            attempt([&] { node(card).sync_visual(); });
        if (layer)
        {
            auto state = get_self<PopupImpl>(layer);
            state->onDismissed = {};
            state->dialogKey = {};
            attempt([&] { layer.IsOpen(false); });
            attempt([&] { layer.Child(nullptr); });
            attempt([&] { layer.XamlRoot(nullptr); });
            popup.set(nullptr);
        }
        else if (opened && inPlace) attempt([&] { announce(false); });
        if (auto outer = container.get(); restore && outer && !outer.Child())
            attempt([&] { outer.Child(restore); });
        auto owner = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
        if (owner && !owner->closing)
        {
            if (layer && !transplanted && !XamlRoot() && !visual_parent()) attempt([&] { XamlRoot(root); });
            if (prior && prior.XamlRoot() == root && prior.FocusState() == Xaml::FocusState::Unfocused)
                attempt([&] { prior.Focus(Xaml::FocusState::Programmatic); });
        }
        previousFocus = {};
        ownerRoot = {};
        InvalidateMeasure();
        if (opened) attempt([&] { Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Hide, self()); });
        if (!error)
        {
            attempt([&]
            {
                raise<DialogHandler<Controls::ContentDialogClosedEventArgs>>(L"Microsoft.UI.Xaml.Controls.ContentDialog.Closed",
                    value, make<ContentDialogClosedEventArgs>(result));
            });
        }
        clicking = closing = ending = finishing = opened = inPlace = transplanted = false;
        pending.reset();
        request->error = error;
        request->result = result;
        request->ready = true;
        if (auto resume = std::exchange(request->resume, {})) resume.resume();
    }

    void ContentDialog::changing_root(bool live)
    {
        if (!live && pending && !finishing && (inPlace || transplanted || !popup.get())) finish(Result::None);
        ContentControl::changing_root(live);
    }

    bool ContentDialog::DefaultIsPrimaryButtonEnabled() { return true; }

    bool ContentDialog::DefaultIsSecondaryButtonEnabled() { return true; }

    ContentDialog::Operation ContentDialog::ShowAsync() { return ShowAsync(Placement::Popup); }

    Xaml::Thickness ContentDialog::inset() { return {}; }

    bool ContentDialog::showing() const { return visible; }

    bool ContentDialog::is_in_place() const { return inPlace; }

    bool ContentDialog::is_closing() const { return closing; }
}
#endif

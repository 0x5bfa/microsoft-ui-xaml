// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_AUTOSUGGESTBOXTEMPLATE)
    AutoSuggestBox::Visual AutoSuggestBox::default_content()
    {
        Controls::Grid face;
        Controls::StackPanel root;
        get_self<Xaml::implementation::FrameworkElement>(root.as<Element>())->scopeRoot = true;
        root.Children().Append(face);
        Controls::TextBox input;
        input.Name(L"TextBox");
        face.Children().Append(input);
        Controls::Button button;
        button.Name(L"QueryButton");
        button.IsTabStop(false);
        button.Width(32);
        button.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        if (Automation::AutomationProperties::GetName(button).empty())
            Automation::AutomationProperties::SetName(button, mux::runtime::localized_string(5331, L"Search"));
        face.Children().Append(button);
        return root;
    }

    void AutoSuggestBox::detach()
    {
        show(false);
        if (timer) timer.Stop();
        generation.reset();
        pending.set(nullptr);
        if (auto input = editor.get())
        {
            input.TextChanged(changedToken);
            input.PreviewKeyDown(keyToken);
            input.Loaded(loadedToken);
            input.CandidateWindowBoundsChanged(candidateToken);
            input.Header(nullptr);
            input.Description(nullptr);
        }
        if (auto button = query.get())
        {
            button.Click(buttonToken);
            button.Content(nullptr);
        }
        if (auto target = list.get())
        {
            target.SelectionChanged(selectionToken);
            target.PreviewKeyDown(listKeyToken);
            if (auto view = target.try_as<Controls::ListViewBase>()) view.ItemClick(clickToken);
            else target.PointerReleased(clickToken);
            target.ItemsSource(nullptr);
        }
        if (auto part = popup.get()) part.Closed(closedToken);
        else if (auto drop = flyout.get()) drop.Closed(closedToken);
        list.set(nullptr);
        flyout.set(nullptr);
        frame = {};
        popup = {};
        editor = {};
        query = {};
    }

    void AutoSuggestBox::OnApplyTemplate()
    {
        detach();
        auto input = GetTemplateChild(L"TextBox").try_as<Controls::TextBox>();
        editor = input;
        if (!input) return;
        auto weak = get_weak();
        auto key = [weak](auto const&, KeyArgs const& args)
        {
            if (auto owner = weak.get()) owner->OnKeyDown(args);
        };
        keyToken = input.PreviewKeyDown(key);
        loadedToken = input.Loaded([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->query_button();
        });
        candidateToken = input.CandidateWindowBoundsChanged([weak](auto const&, auto const& args)
        {
            if (auto owner = weak.get())
            {
                owner->candidate = args.Bounds();
                owner->visibility();
            }
        });
        changedToken = input.TextChanged([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->editor_changed();
        });
        lastText = input.Text();
        typed = Text();
        popup = GetTemplateChild(L"SuggestionsPopup").try_as<Primitives::Popup>();
        frame = GetTemplateChild(L"SuggestionsContainer").try_as<Controls::Border>();
        auto target = GetTemplateChild(L"SuggestionsList").try_as<List>();
        if (!target)
        {
            target = Controls::ListView{};
            target.Name(L"SuggestionsList");
        }
        list.set(target);
        target.IsTabStop(false);
        selectionToken = target.SelectionChanged([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->choose();
        });
        listKeyToken = target.PreviewKeyDown(key);
        if (auto view = target.try_as<Controls::ListViewBase>())
        {
            view.IsItemClickEnabled(true);
            clickToken = view.ItemClick([weak](auto const&, Controls::ItemClickEventArgs const& args)
            {
                if (auto owner = weak.get()) owner->clicked(args.ClickedItem());
            });
        }
        else
        {
            // SelectorItem handles the pointer release itself. Listen after its class handler.
            clickToken = node(target).AddEvent<Input::PointerEventHandler>(L"Microsoft.UI.Xaml.UIElement.PointerReleased",
                [weak](auto const&, Input::PointerRoutedEventArgs const& args)
                {
                    auto owner = weak.get();
                    if (!owner) return;
                    auto listPart = owner->suggestions();
                    for (auto row = args.OriginalSource().try_as<Visual>(); row && row != listPart; row = node(row).visual_parent())
                    {
                        auto index = listPart.IndexFromContainer(row);
                        if (index >= 0 && index == listPart.SelectedIndex())
                        {
                            owner->clicked(listPart.SelectedItem());
                            break;
                        }
                    }
                }, true);
        }
        auto closed = [weak](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && owner->showing)
            {
                owner->showing = false;
                owner->IsSuggestionListOpen(false);
            }
        };
        if (auto part = popup.get())
        {
            part.IsLightDismissEnabled(true);
            part.LightDismissOverlayMode(LightDismissOverlayMode());
            if (!part.Child()) part.Child(target);
            closedToken = part.Closed(closed);
        }
        else
        {
            Controls::Border container;
            container.Name(L"SuggestionsContainer");
            container.Child(target);
            if (auto themed = resource(L"AutoSuggestBoxSuggestionsListBackground"))
                container.Background(themed->try_as<Media::Brush>());
            frame = container;
            Controls::Flyout drop;
            drop.Content(container);
            drop.LightDismissOverlayMode(LightDismissOverlayMode());
            closedToken = drop.Closed(closed);
            flyout.set(drop);
        }
        sync_list();
        sync_editor();
        edit(Text(), Reason::ProgrammaticChange);
        if (IsSuggestionListOpen()) show(true);
    }

    void AutoSuggestBox::query_button()
    {
        auto button = GetTemplateChild(L"QueryButton").try_as<Controls::Button>();
        if (!button)
            if (auto input = editor.get())
                button = get_self<TextBox>(input)->GetTemplateChild(L"QueryButton").try_as<Controls::Button>();
        if (button != query.get())
        {
            if (auto old = query.get()) { old.Click(buttonToken); old.Content(nullptr); }
            query = button;
            if (button) buttonToken = button.Click([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->submit(nullptr);
            });
        }
        if (button)
        {
            if (button.Content() != QueryIcon()) button.Content(QueryIcon());
            button.Visibility(QueryIcon() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto input = editor.get(); input && !Template()) input.Margin({ 0, 0, QueryIcon() ? 32. : 0., 0 });
        }
    }

    void AutoSuggestBox::sync_editor()
    {
        if (auto input = editor.get())
        {
            text_entry::editor_style(*this, input);
            if (input.Style() != TextBoxStyle()) input.Style(TextBoxStyle());
            input.Header(Header());
            input.Description(Description());
            input.PlaceholderText(PlaceholderText());
            input.DesiredCandidateWindowAlignment(Controls::CandidateWindowAlignment::BottomEdge);
#ifdef MUX_PRERELEASE
            input.HeaderPlacement(HeaderPlacement());
#endif
            query_button();
            corners();
        }
    }

    void AutoSuggestBox::sync_list()
    {
        if (auto target = list.get())
        {
            text_entry::Guard guard(ignoreSelection);
            target.DisplayMemberPath(DisplayMemberPath());
            target.ItemTemplate(ItemTemplate());
            target.ItemTemplateSelector(ItemTemplateSelector());
            target.ItemContainerStyle(ItemContainerStyle());
            target.ItemContainerStyleSelector(ItemContainerStyleSelector());
            if (ItemsPanel() || !Template()) target.ItemsPanel(ItemsPanel());
            if (target.ItemsSource() != Items()) target.ItemsSource(Items());
        }
    }

    void AutoSuggestBox::show(bool open)
    {
        if (!editor.get() || showing == open) return;
        if (open && (!XamlRoot() || !IsEnabled())) return;
        text_entry::Guard guard(suppressOpen);
        showing = open;
        if (open)
        {
            if (auto input = editor.get(); input.FocusState() == Xaml::FocusState::Unfocused)
                input.Focus(Xaml::FocusState::Programmatic);
            position();
        }
        if (auto part = popup.get()) part.IsOpen(open);
        else if (auto drop = flyout.get())
        {
            if (open) drop.ShowAt(element());
            else drop.Hide();
        }
        corners();
    }

    void AutoSuggestBox::visibility()
    {
        auto input = editor.get();
        if (!input || suppressOpen) return;
        bool open = (input.FocusState() != Xaml::FocusState::Unfocused || showing) &&
            Items().Size() > 0 && position() > 0;
        if (IsSuggestionListOpen() != open) IsSuggestionListOpen(open);
    }

    double AutoSuggestBox::position()
    {
        auto target = list.get();
        if (!target || arranging) return 0;
        text_entry::Guard guard(arranging);
        auto bounds = absolute();
        auto root = XamlRoot();
        auto height = root ? root.Size().Height : INFINITY;
        double aboveSpace = std::max(0.f, bounds.Y);
        double belowSpace = std::max(0.f, height - bounds.Y - bounds.Height);
        double offset = 0;
        if (candidate.Height > 0 && candidate.X < bounds.X + bounds.Width && candidate.X + candidate.Width > bounds.X)
        {
            if (candidate.Y >= bounds.Y)
            {
                offset = std::max(0.f, candidate.Y + candidate.Height - bounds.Y - bounds.Height);
                belowSpace = std::max(0., belowSpace - offset);
            }
            else aboveSpace = std::min(aboveSpace, std::max(0., double(candidate.Y)));
        }
        above = AutoMaximizeSuggestionArea() && belowSpace < 178 && aboveSpace > belowSpace;
        auto space = above ? aboveSpace : belowSpace;
        double maximum = MaxSuggestionListHeight() < 0 ? space : std::min(space, MaxSuggestionListHeight());
        target.MaxHeight(maximum);
        if (bounds.Width > 0) target.Width(bounds.Width);
        if (auto part = popup.get())
            part.VerticalOffset(above ? -std::min<double>(maximum, target.ActualHeight()) : bounds.Height + offset);
        if (auto drop = flyout.get())
            drop.Placement(above ? Primitives::FlyoutPlacementMode::TopEdgeAlignedLeft :
                Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft);
        corners();
        return maximum;
    }

    void AutoSuggestBox::corners()
    {
        using Helper = Primitives::implementation::AutoSuggestBoxHelper;
        if (!Helper::GetKeepInteriorCornersSquare(self().as<Controls::AutoSuggestBox>())) return;
        auto text = CornerRadius(), overlay = text;
        if (auto value = resource(L"OverlayCornerRadius")) overlay = value->try_as<Xaml::CornerRadius>().value_or(text);
        if (showing)
        {
            auto& top = above ? overlay : text;
            auto& bottom = above ? text : overlay;
            top.BottomLeft = top.BottomRight = bottom.TopLeft = bottom.TopRight = 0;
        }
        if (auto input = editor.get()) input.CornerRadius(text);
        if (auto border = frame.get()) border.CornerRadius(overlay);
    }

    AutoSuggestBox::Size AutoSuggestBox::ArrangeOverride(Size const& size)
    {
        auto result = ItemsControl::ArrangeOverride(size);
        if (showing) position();
        else if (IsSuggestionListOpen()) show(true);
        return result;
    }

    void AutoSuggestBox::changing_root(bool live)
    {
        if (!live)
        {
            IsSuggestionListOpen(false);
            if (timer) timer.Stop();
            pending.set(nullptr);
            generation.reset();
        }
        ItemsControl::changing_root(live);
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBoxQuerySubmittedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBoxSuggestionChosenEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBoxTextChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutoSuggestBoxAutomationPeer/AutoSuggestBoxAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;
    template<typename T>
    using SuggestHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::AutoSuggestBox, T>;

    AutoSuggestBox::Peer AutoSuggestBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::AutoSuggestBoxAutomationPeer(self().as<Controls::AutoSuggestBox>());
    }

    void AutoSuggestBox::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) detach();
        // ItemsPanel belongs to the suggestions list, not the editor's visual tree.
        if (&key == &ItemsPanelDescriptor && applied && !Template())
        {
            Control::replaced(key, old, next);
            sync_list();
            return;
        }
        ValidationBase::replaced(key, old, next);
        if (&key == &TextDescriptor)
        {
            if (!editing) edit(Text(), Reason::ProgrammaticChange);
            validate_input();
        }
        else if (&key == &IsSuggestionListOpenDescriptor)
        {
            show(IsSuggestionListOpen());
            if (!IsSuggestionListOpen()) clear_choice();
        }
        else if (&key == &MaxSuggestionListHeightDescriptor || &key == &AutoMaximizeSuggestionAreaDescriptor)
            visibility();
        else if (&key == &LightDismissOverlayModeDescriptor)
        {
            if (auto drop = flyout.get()) drop.LightDismissOverlayMode(LightDismissOverlayMode());
            if (auto part = popup.get()) part.LightDismissOverlayMode(LightDismissOverlayMode());
        }
        else if (&key == &ItemTemplateDescriptor || &key == &ItemTemplateSelectorDescriptor ||
            &key == &ItemContainerStyleDescriptor || &key == &ItemContainerStyleSelectorDescriptor ||
            &key == &DisplayMemberPathDescriptor || &key == &ItemsPanelDescriptor) sync_list();
        else
        {
            if (!IsEnabled() || Visibility() != Xaml::Visibility::Visible) IsSuggestionListOpen(false);
            sync_editor();
        }
    }

    void AutoSuggestBox::edit(hstring const& value, Reason cause)
    {
        if (auto input = editor.get(); input && input.Text() != value)
        {
            reason = cause;
            text_entry::text(input, value, true);
            if (input.Text() != value) reason = Reason::UserInput;
        }
    }

    void AutoSuggestBox::editor_changed()
    {
        auto input = editor.get();
        if (!input) return;
        auto value = input.Text();
        auto cause = std::exchange(reason, Reason::UserInput);
        if (value == lastText) return;
        lastText = value;
        generation = std::make_shared<int>(0);
        auto args = make_self<AutoSuggestBoxTextChangedEventArgs>();
        args->generation = generation;
        args->Reason(cause);
        pending.set(args.as<Controls::AutoSuggestBoxTextChangedEventArgs>());
        {
            text_entry::Guard guard(editing);
            if (Text() != value) update(TextDescriptor, Source::Local, box_value(value));
        }
        if (cause == Reason::UserInput)
        {
            typed = value;
            clear_choice();
            visibility();
        }
        else if (cause == Reason::ProgrammaticChange)
        {
            typed = value;
            clear_choice();
        }
        // The legacy edit timer coalesces consecutive changes. CheckCurrent expires as
        // soon as the next edit arrives, even before that edit is delivered to clients.
        if (!timer)
        {
            auto queue = DispatcherQueue();
            if (!queue) { deliver_change(); return; }
            timer = queue.CreateTimer();
            timer.IsRepeating(false);
            timer.Interval(std::chrono::milliseconds(150));
            timer.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->deliver_change();
            });
        }
        timer.Stop();
        timer.Start();
    }

    void AutoSuggestBox::deliver_change()
    {
        auto args = pending.get();
        pending.set(nullptr);
        if (args)
            raise<SuggestHandler<Controls::AutoSuggestBoxTextChangedEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.AutoSuggestBox.TextChanged", self().as<Controls::AutoSuggestBox>(), args);
    }

    void AutoSuggestBox::clear_choice()
    {
        if (auto target = list.get(); target && target.SelectedIndex() >= 0)
        {
            text_entry::Guard guard(ignoreSelection);
            target.SelectedIndex(-1);
        }
    }

    void AutoSuggestBox::choose()
    {
        auto target = list.get();
        if (!target || ignoreSelection) return;
        auto item = target.SelectedItem();
        if (!item) return;
        if (auto view = target.try_as<Controls::ListViewBase>()) view.ScrollIntoView(item);
        else if (auto box = target.try_as<Controls::ListBox>()) box.ScrollIntoView(item);
        if (UpdateTextOnSelect())
        {
            auto content = TextMemberPath().empty() ? item : mux::runtime::item_value(item, TextMemberPath());
            edit(mux::runtime::item_text(content), Reason::SuggestionChosen);
        }
        raise<SuggestHandler<Controls::AutoSuggestBoxSuggestionChosenEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.AutoSuggestBox.SuggestionChosen", self().as<Controls::AutoSuggestBox>(),
            make<AutoSuggestBoxSuggestionChosenEventArgs>(item));
    }

    void AutoSuggestBox::clicked(Object const& item)
    {
        if (!item) return;
        // ListView raises ItemClick before committing selection. Complete the query
        // after its SelectionChanged handler has updated the editor and raised SuggestionChosen.
        auto dispatch = [weak = get_weak(), item]
        {
            if (auto owner = weak.get(); owner && owner->IsSuggestionListOpen()) owner->submit(item);
        };
        if (auto queue = DispatcherQueue(); queue && queue.TryEnqueue(dispatch)) return;
        if (auto target = list.get(); target && target.SelectedItem() != item) target.SelectedItem(item);
        dispatch();
    }

    void AutoSuggestBox::submit(Object const& chosen)
    {
        if (!chosen) clear_choice();
        auto input = editor.get();
        auto queryText = input ? input.Text() : Text();
        raise<SuggestHandler<Controls::AutoSuggestBoxQuerySubmittedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.AutoSuggestBox.QuerySubmitted", self().as<Controls::AutoSuggestBox>(),
            make<AutoSuggestBoxQuerySubmittedEventArgs>(queryText, chosen));
        IsSuggestionListOpen(false);
    }

    void AutoSuggestBox::items_changed(Change const& change)
    {
        ItemsControl::items_changed(change);
        if (deferred || !editor.get()) return;
        // Wait for the list's own collection observer before measuring it.
        auto dispatch = [weak = get_weak()]
        {
            if (auto owner = weak.get())
            {
                owner->deferred = false;
                owner->visibility();
                if (auto target = owner->suggestions())
                    if (auto current = Automation::Peers::FrameworkElementAutomationPeer::FromElement(target))
                        current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::StructureChanged);
            }
        };
        deferred = true;
        if (auto queue = DispatcherQueue(); queue && queue.TryEnqueue(dispatch)) return;
        dispatch();
    }

    void AutoSuggestBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        if (auto input = editor.get(); input && !suppressOpen)
        {
            if (args.OriginalSource() == self()) input.Focus(Xaml::FocusState::Programmatic);
            if (!input.Text().empty()) visibility();
        }
    }

    void AutoSuggestBox::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        if (text_entry::focus_moved_within(*this, args, list.get())) return;
        IsSuggestionListOpen(false);
    }

    void AutoSuggestBox::OnKeyDown(KeyArgs const& args)
    {
        if (args.Handled() || !IsEnabled()) return;
        auto target = list.get();
        if (!target) return;
        auto key = args.Key();
        auto open = IsSuggestionListOpen();
        auto selected = target.SelectedIndex();
        if (key == Key::Up || key == Key::Down || key == Key::GamepadDPadUp || key == Key::GamepadDPadDown)
        {
            if (!open) return;
            auto count = int32_t(target.Items().Size());
            bool forward = (key == Key::Down || key == Key::GamepadDPadDown) != above;
            bool gamepad = key == Key::GamepadDPadUp || key == Key::GamepadDPadDown;
            if (count && !(count == 1 && selected == 0))
            {
                auto next = selected == -1 ? (forward ? 0 : count - 1) : selected + (forward ? 1 : -1);
                if (next < 0 || next == count)
                {
                    edit(typed, Reason::ProgrammaticChange);
                    clear_choice();
                }
                else if (!(gamepad && selected < 0 && !forward))
                {
                    target.SelectedIndex(next);
                    if (gamepad)
                        if (auto row = target.ContainerFromIndex(next).try_as<Visual>()) row.Focus(Xaml::FocusState::Keyboard);
                }
            }
        }
        else if (key == Key::Escape || key == Key::GamepadB || key == Key::Tab)
        {
            if (!open) return;
            edit(typed, Reason::ProgrammaticChange);
            IsSuggestionListOpen(false);
            if (key == Key::Tab) return;
        }
        else if (key == Key::Enter || key == Key::GamepadA)
            submit(open ? target.SelectedItem() : nullptr);
        else return;
        args.Handled(true);
    }

    double AutoSuggestBox::DefaultMaxSuggestionListHeight() { return INFINITY; }

    bool AutoSuggestBox::DefaultUpdateTextOnSelect() { return true; }

    bool AutoSuggestBox::DefaultAutoMaximizeSuggestionArea() { return true; }

    AutoSuggestBox::List AutoSuggestBox::suggestions() { return list.get(); }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_AUTOSUGGESTBOX
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutoSuggestBoxAutomationPeer/AutoSuggestBoxAutomationPeer.cpp"
#undef WINUI_XAML_AUTOSUGGESTBOX
}

#endif

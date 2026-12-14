// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBoxQuerySubmittedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBoxSuggestionChosenEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBoxTextChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutoSuggestBoxAutomationPeer/AutoSuggestBoxAutomationPeer.mux.h"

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
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    void AutoSuggestBoxAutomationPeer::Invoke()
    {
        auto control = Owner().try_as<Controls::AutoSuggestBox>();
        if (!control || !control.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        get_self<Controls::implementation::AutoSuggestBox>(control)->submit(nullptr);
    }

    collections::IVectorView<AutomationPeer::Peer> AutoSuggestBoxAutomationPeer::GetControlledPeersCore()
    {
        auto control = Owner().try_as<Controls::AutoSuggestBox>();
        if (control && control.IsSuggestionListOpen())
        {
            auto target = get_self<Controls::implementation::AutoSuggestBox>(control)->suggestions();
            if (target)
            {
                auto result = single_threaded_vector<Peer>();
                if (auto related = CreatePeerForElement(target)) result.Append(related);
                return result.GetView();
            }
        }
        return FrameworkElementAutomationPeer::GetControlledPeersCore();
    }
}

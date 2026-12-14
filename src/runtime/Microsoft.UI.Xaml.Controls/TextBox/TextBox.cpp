// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBoxBeforeTextChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBoxSelectionChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBoxTextChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextChangedEventArgs/TextChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    template<typename Args>
    using TextHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Args>;

    bool TextBox::allow_text(hstring const& value)
    {
        auto args = make<TextBoxBeforeTextChangingEventArgs>(value);
        raise<TextHandler<Controls::TextBoxBeforeTextChangingEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.BeforeTextChanging", self().as<Controls::TextBox>(), args);
        if (!args.Cancel()) return true;
        // RichEdit restores its previous buffer and discards the undo stack on cancellation.
        ClearUndoRedoHistory();
        return false;
    }

    void TextBox::Text(hstring const& value)
    {
        apply({ value }, Action::Assign);
    }

    void TextBox::apply(State const& state, Action action)
    {
        auto old = Text();
        if (old == state.text)
        {
            if (action != Action::Assign) select(state.anchor, state.caret);
            return;
        }
        // BeforeTextChanging observes the old public value. A nested edit supersedes this one.
        if (!protectedInput && action != Action::Compose && (!allow_text(state.text) || Text() != old)) return;
        if ((action == Action::Undo && undo.empty()) || (action == Action::Redo && redo.empty())) return;
        edit = Edit{ action, state.anchor, state.caret };
        struct Reset { std::optional<Edit>& value; ~Reset() { value.reset(); } } reset{ edit };
        if (action == Action::Assign) SetValue(TextProperty(), box_value(state.text));
        else update(TextDescriptor, Source::Local, box_value(state.text));
    }

    void TextBox::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &MaxLengthDescriptor && unbox_value<int32_t>(next) < 0) throw hresult_invalid_argument();
        if (&key == &TextWrappingDescriptor && unbox_value<Xaml::TextWrapping>(next) == Xaml::TextWrapping::WrapWholeWords)
            throw hresult_invalid_argument();
        // Direct dependency-property and binding writes bypass the projected setter.
        if (&key == &TextDescriptor && !edit && !reverting)
            canceled = !allow_text(unbox_value_or<hstring>(next, hstring{}));
    }

    void TextBox::replaced(Property const& key, Object const& old, Object const& next)
    {
        ValidationBase::replaced(key, old, next);
        if (&key == &TextDescriptor || &key == &IsSpellCheckEnabledDescriptor || &key == &LanguageDescriptor ||
            &key == &InputScopeDescriptor || &key == &IsReadOnlyDescriptor)
            proofingValid = false;
        if (&key == &TextDescriptor)
        {
            if (reverting) return;
            if (std::exchange(canceled, false))
            {
                reverting = true;
                struct Reset { bool& value; ~Reset() { value = false; } } reset{ reverting };
                update(TextDescriptor, Source::Local, old);
                return;
            }
            auto operation = edit.value_or(Edit{ Action::Assign, 0, 0 });
            edit.reset();
            State previous{ unbox_value_or<hstring>(old, hstring{}), anchor, caret };
            switch (operation.action)
            {
            case Action::Compose:
                break;
            case Action::Assign:
                composition.reset();
                undo.clear();
                redo.clear();
                break;
            case Action::Replace:
                if (undo.size() == 100) undo.erase(undo.begin());
                undo.push_back(previous);
                redo.clear();
                break;
            case Action::Undo:
                undo.pop_back();
                redo.push_back(previous);
                break;
            case Action::Redo:
                redo.pop_back();
                undo.push_back(previous);
                break;
            }
            history_changed();
            refresh();
            if (!changing)
            {
                changing = true;
                struct Reset { bool& value; ~Reset() { value = false; } } reset{ changing };
                raise<TextHandler<Controls::TextBoxTextChangingEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.TextBox.TextChanging", self().as<Controls::TextBox>(),
                    make<TextBoxTextChangingEventArgs>(true));
            }
            queue_event<Controls::TextChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBox.TextChanged",
                self(), make<TextChangedEventArgs>(self()));
            if (auto current = peer.get())
            {
                current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::TextPatternOnTextChanged);
                current.RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::ValueProperty(), old, next);
            }
            if (Text() == unbox_value_or<hstring>(next, hstring{}) && anchor == previous.anchor && caret == previous.caret)
                select(operation.anchor, operation.caret);
            if (Text() == unbox_value_or<hstring>(next, hstring{})) validate_input();
            return;
        }
        if (&key == &IsReadOnlyDescriptor)
        {
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::IsReadOnlyProperty(), old, next);
            if (IsReadOnly()) end_composition();
        }
        if (&key == &InputScopeDescriptor && inputWindow) input_scope();
        if (&key == &TextAlignmentDescriptor)
            update(HorizontalTextAlignmentDescriptor, Source::Local, next);
        else if (&key == &HorizontalTextAlignmentDescriptor)
            update(TextAlignmentDescriptor, Source::Local, next);
        if (&key != &CanUndoDescriptor && &key != &CanRedoDescriptor && &key != &CanPasteClipboardContentDescriptor)
            refresh();
    }

    hstring TextBox::SelectedText()
    {
        auto text = Text();
        auto start = std::min(uint32_t(SelectionStart()), text.size());
        return hstring(std::wstring_view(text).substr(start, SelectionLength()));
    }

    void TextBox::SelectedText(hstring const& value)
    {
        replace(SelectionStart(), SelectionLength(), value, false);
    }

    void TextBox::Select(int32_t start, int32_t length)
    {
        if (start < 0 || length < 0) throw hresult_invalid_argument();
        auto count = int32_t(Text().size());
        start = std::min(start, count);
        select(start, start + std::min(length, count - start));
    }

    void TextBox::select(int32_t first, int32_t last)
    {
        auto size = int32_t(Text().size());
        first = std::clamp(first, 0, size);
        last = std::clamp(last, 0, size);
        if (first == anchor && last == caret) return;
        if (auto rich = richInput; rich && !rich->select(first, last)) return;
        if (!selecting)
        {
            auto args = make<TextBoxSelectionChangingEventArgs>(std::min(first, last), std::abs(last - first));
            selecting = true;
            struct Reset { bool& value; ~Reset() { value = false; } } reset{ selecting };
            raise<TextHandler<Controls::TextBoxSelectionChangingEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.SelectionChanging", self().as<Controls::TextBox>(), args);
            size = int32_t(Text().size());
            if (args.Cancel() && std::max(anchor, caret) <= size) return;
        }
        anchor = std::min(first, size);
        caret = std::min(last, size);
        proofingValid = false;
        reveal = true;
        refresh_selection();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        queue_event<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBox.SelectionChanged",
            self(), args.as<Xaml::RoutedEventArgs>());
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::TextPatternOnTextSelectionChanged);
    }

    void TextBox::replace(int32_t start, int32_t length, std::wstring_view value, bool user)
    {
        if (user && (IsReadOnly() || !IsEnabled())) return;
        if (auto sink = protectedInput)
        {
            sink->replace(start, length, value);
            return;
        }
        std::wstring text{ Text() };
        start = std::min(start, int32_t(text.size()));
        length = std::min(length, int32_t(text.size()) - start);
        if (user && !AcceptsReturn())
        {
            if (value.find_first_of(L"\r\n") == 0) return;
            value = value.substr(0, value.find_first_of(L"\r\n"));
        }
        std::wstring insertion(value);
        if (user && !insertion.empty() && CharacterCasing() != Controls::CharacterCasing::Normal)
        {
            auto flags = CharacterCasing() == Controls::CharacterCasing::Lower ? LCMAP_LOWERCASE : LCMAP_UPPERCASE;
            int count = LCMapStringEx(LOCALE_NAME_USER_DEFAULT, flags, value.data(), int(value.size()), nullptr, 0, nullptr, nullptr, 0);
            if (count > 0)
            {
                insertion.resize(count);
                check_bool(LCMapStringEx(LOCALE_NAME_USER_DEFAULT, flags, value.data(), int(value.size()),
                    insertion.data(), count, nullptr, nullptr, 0));
            }
        }
        if (user && MaxLength() > 0)
        {
            auto room = std::max(0, MaxLength() - (int32_t(text.size()) - length));
            if (insertion.size() > size_t(room))
            {
                insertion.resize(room);
                if (!insertion.empty() && IS_HIGH_SURROGATE(insertion.back())) insertion.pop_back();
                if (insertion.empty()) return;
            }
        }
        if (auto rich = richInput)
        {
            rich->replace(start, length, insertion);
            return;
        }
        text.replace(start, length, insertion);
        auto end = start + int32_t(insertion.size());
        apply({ hstring(text), user ? end : start, end }, Action::Replace);
    }

    void TextBox::history_changed()
    {
        update(CanUndoDescriptor, Source::Inherited, box_value(!undo.empty()));
        update(CanRedoDescriptor, Source::Inherited, box_value(!redo.empty()));
    }

    void TextBox::ClearUndoRedoHistory()
    {
        tracking.check_thread();
        undo.clear();
        redo.clear();
        history_changed();
    }

    void TextBox::Undo()
    {
        if (!IsReadOnly() && !undo.empty()) apply(State(undo.back()), Action::Undo);
    }

    void TextBox::Redo()
    {
        if (!IsReadOnly() && !redo.empty()) apply(State(redo.back()), Action::Redo);
    }
}

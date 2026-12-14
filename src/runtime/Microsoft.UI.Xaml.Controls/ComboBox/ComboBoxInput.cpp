// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBox/ComboBoxTextSubmittedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;
    using Trigger = Controls::ComboBoxSelectionChangedTrigger;

    hstring ComboBox::display_text(Object const& item)
    {
        if (!item) return {};
        auto value = item;
        if (auto row = item.try_as<Controls::ComboBoxItem>())
            value = row == swapped.get() ? selectionContent.get() : row.Content();
        else if (!DisplayMemberPath().empty() && !item.try_as<hstring>())
            value = mux::runtime::item_value(item, DisplayMemberPath());
        if (auto text = value.try_as<Controls::TextBlock>()) return text.Text();
        return mux::runtime::item_text(value);
    }

    int32_t ComboBox::search(hstring const& text, int32_t start, bool exact)
    {
        if (text.empty()) return -1;
        auto items = Items();
        auto count = int32_t(items.Size());
        for (int32_t i = 0; i < count; ++i)
        {
            auto index = (start + i) % count;
            auto label = display_text(items.GetAt(index));
            auto source = std::wstring_view(label);
            while (!source.empty() && source.front() == L' ') source.remove_prefix(1);
            if (exact)
            {
                if (source.size() == text.size() && _wcsicmp(source.data(), text.c_str()) == 0) return index;
            }
            else if (text.size() <= source.size() && FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
                FIND_STARTSWITH | NORM_IGNORECASE | NORM_IGNOREKANATYPE | NORM_IGNOREWIDTH |
                NORM_LINGUISTIC_CASING | LINGUISTIC_IGNOREDIACRITIC, source.data(), int(source.size()),
                text.c_str(), int(text.size()), nullptr, nullptr, nullptr, 0) >= 0) return index;
        }
        return -1;
    }

    void ComboBox::set_text(hstring const& value, uint32_t start)
    {
        if (writingText) return;
        writingText = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ writingText };
        caret = std::min(start, value.size());
        selectedLength = value.size() - caret;
        if (Text() != value) Text(value);
        if (auto text = editor.get())
        {
            if (text.Text() != value) text.Text(value);
            text.Select(int32_t(caret), int32_t(selectedLength));
        }
    }

    void ComboBox::remember_selection()
    {
        if (saved) return;
        originalIndex = SelectedIndex();
        originalItem.set(SelectedItem());
        originalText = Text();
        saved = true;
    }

    void ComboBox::edited(hstring const& text, bool backspace)
    {
        remember_selection();
        editing = true;
        previewIndex = IsTextSearchEnabled() ? search(text, 0, backspace) : -1;
        auto match = previewIndex >= 0 ? display_text(Items().GetAt(previewIndex)) : text;
        if (previewIndex >= 0 && SelectionChangedTrigger() == Trigger::Always)
        {
            select_only(previewIndex);
            editing = true;
        }
        set_text(match, text.size());
        if (IsDropDownOpen())
        {
            if (previewIndex >= 0) scroll_to(previewIndex);
            refresh_containers();
        }
        update_content();
    }

    void ComboBox::submit(bool cancel)
    {
        if (submitted) return;
        submitted = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ submitted };
        if (cancel && saved)
        {
            if (originalIndex >= 0) select_only(originalIndex);
            else if (IsEditable() && originalItem.get()) SelectedItem(originalItem.get());
            else select_only(-1);
            if (IsEditable()) set_text(originalText, 0);
        }
        else if (IsEditable() && editing)
        {
            auto text = Text();
            if (previewIndex >= 0 && uint32_t(previewIndex) < Items().Size()) select_only(previewIndex);
            else if (std::wstring_view(text).find_first_not_of(L' ') != std::wstring_view::npos &&
                !(SelectedIndex() < 0 && SelectedItem() && display_text(SelectedItem()) == text))
            {
                auto args = make<ComboBoxTextSubmittedEventArgs>(text);
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::ComboBox,
                    Controls::ComboBoxTextSubmittedEventArgs>;
                raise<Handler>(L"Microsoft.UI.Xaml.Controls.ComboBox.TextSubmitted", self().as<Controls::ComboBox>(), args);
                if (!args.Handled())
                {
                    // The handler may have appended an exact match to Items.
                    int32_t index = search(text, 0, true);
                    if (index >= 0) select_only(index);
                    else SelectedItem(box_value(text));
                }
            }
            set_text(display_text(SelectedItem()), 0);
        }
        editing = saved = false;
        originalIndex = previewIndex = -1;
        originalItem.set(nullptr);
        originalText.clear();
        searchText.clear();
    }

    void ComboBox::finish(bool cancel)
    {
        if (IsDropDownOpen())
        {
            cancelPending = cancel;
            IsDropDownOpen(false);
        }
        else
        {
            submit(cancel);
            update_content();
        }
    }

    void ComboBox::activate(int32_t index, bool)
    {
        if (!selectable(index)) return;
        editing = false;
        select_only(index);
        finish(false);
        if (IsEditable() && editor.get()) editor.get().Focus(Xaml::FocusState::Programmatic);
        else Focus(Xaml::FocusState::Programmatic);
    }

    bool ComboBox::highlighted(int32_t index, bool isSelected)
    {
        if (IsDropDownOpen() && SelectionChangedTrigger() == Trigger::Committed)
            return index >= 0 && index == previewIndex;
        return isSelected;
    }

    void ComboBox::preview(int32_t index)
    {
        if (!selectable(index)) return;
        previewIndex = index;
        if (SelectionChangedTrigger() == Trigger::Always) select_only(index);
        if (IsEditable())
        {
            editing = true;
            set_text(display_text(Items().GetAt(index)), 0);
            scroll_to(index);
        }
        else focus_item(index, Xaml::FocusState::Keyboard);
        refresh_containers();
    }

    void ComboBox::OnCharacterReceived(CharacterArgs const& args)
    {
        if (!IsEnabled() || args.Handled() || args.Character() < 0x20) return;
        auto character = wchar_t(args.Character());
        if (IsEditable())
        {
            if (editor.get()) return;
            auto value = std::wstring(Text());
            value.replace(caret, selectedLength, 1, character);
            auto position = caret + 1;
            edited(hstring(value), false);
            if (position < value.size()) { caret = position; selectedLength = 0; }
        }
        else
        {
            if (!IsTextSearchEnabled()) return;
            auto now = GetTickCount64();
            bool first = searchText.empty() || now - searchTime > 1000;
            if (first) searchText.clear();
            searchTime = now;
            auto current = SelectedIndex();
            if (searchText.size() <= 256) searchText = searchText + hstring(std::wstring_view(&character, 1));
            auto found = search(searchText, first ? current + 1 : std::max(0, current), false);
            if (found >= 0)
            {
                select_only(found);
                if (IsDropDownOpen()) focus_item(found, Xaml::FocusState::Keyboard);
            }
        }
        args.Handled(true);
    }

    void ComboBox::OnKeyDown(KeyArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto key = args.Key();
        auto open = IsDropDownOpen();
        bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
        bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (key == Key::Escape || key == Key::GamepadB)
        {
            if (!open && !IsEditable()) return;
            finish(true);
        }
        else if (key == Key::Tab)
        {
            if (open || IsEditable()) finish(false);
            return;
        }
        else if ((key == Key::F4 && !alt && !control) || (alt && (key == Key::Up || key == Key::Down)))
            IsDropDownOpen(!open);
        else if (key == Key::Enter || key == Key::Space || key == Key::GamepadA)
        {
            if (key == Key::Space && (IsEditable() ||
                (IsTextSearchEnabled() && !searchText.empty() && GetTickCount64() - searchTime <= 1000))) return;
            if (open)
            {
                if (!IsEditable() && previewIndex >= 0)
                {
                    if (control && selected(previewIndex)) select_only(-1);
                    else activate(previewIndex, false);
                }
                else finish(false);
            }
            else if (IsEditable() && key == Key::Enter) finish(false);
            else IsDropDownOpen(true);
        }
        else if (IsEditable() && !editor.get() && (key == Key::Back || key == Key::Delete))
        {
            auto value = std::wstring(Text());
            if (!selectedLength && key == Key::Back && caret) { --caret; selectedLength = 1; }
            if (!selectedLength && key == Key::Delete && caret < value.size()) selectedLength = 1;
            if (selectedLength)
            {
                auto position = caret;
                value.erase(position, selectedLength);
                edited(hstring(value), true);
                caret = position;
                selectedLength = 0;
            }
        }
        else if (IsEditable() && !editor.get() && control && key == Key::A)
        {
            caret = 0;
            selectedLength = Text().size();
        }
        else if (IsEditable() && (key == Key::Home || key == Key::End || key == Key::Left || key == Key::Right))
        {
            if (editor.get()) return;
            auto size = Text().size();
            if (key == Key::Home) caret = 0;
            else if (key == Key::End) caret = size;
            else if (key == Key::Left && caret && !selectedLength) --caret;
            else if (key == Key::Right) caret = std::min(size, caret + std::max(1u, selectedLength));
            selectedLength = 0;
        }
        else if (!open && IsEditable() && (key == Key::Up || key == Key::Down)) IsDropDownOpen(true);
        else
        {
            if (key == Key::Left || key == Key::Right) return;
            auto index = navigate(key, open ? previewIndex : SelectedIndex());
            if (index < 0) return;
            if (open) preview(index);
            else select_only(index);
        }
        args.Handled(true);
    }

    void ComboBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        Selector::OnGotFocus(args);
        if (IsEditable() && args.OriginalSource() == self())
            if (auto text = editor.get()) text.Focus(Xaml::FocusState::Programmatic);
    }

    void ComboBox::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        if (IsDropDownOpen() && showing) return;
        Selector::OnLostFocus(args);
        if (!active && editing) finish(false);
    }

    void ComboBox::OnPointerEntered(PointerArgs const&)
    {
        pointerOver = true;
        update_state(true);
    }

    void ComboBox::OnPointerExited(PointerArgs const&)
    {
        pointerOver = pressed = false;
        update_state(true);
    }

    void ComboBox::OnPointerPressed(PointerArgs const& args)
    {
        if (!IsEnabled() || !args.GetCurrentPoint(self()).Properties().IsLeftButtonPressed()) return;
        if (IsEditable() && editor.get())
            for (auto source = args.OriginalSource().try_as<Visual>(); source; source = node(source).visual_parent())
                if (source == editor.get()) return;
        Focus(Xaml::FocusState::Pointer);
        pressed = true;
        update_state(true);
        args.Handled(true);
    }

    void ComboBox::OnPointerReleased(PointerArgs const& args)
    {
        if (!std::exchange(pressed, false)) return;
        args.Handled(true);
        if (IsEnabled()) IsDropDownOpen(!IsDropDownOpen());
        update_state(true);
    }

    void ComboBox::OnPointerCaptureLost(PointerArgs const&)
    {
        pressed = false;
        update_state(true);
    }

    void ComboBox::OnPointerWheelChanged(PointerArgs const& args)
    {
        if (!IsEnabled() || !active) return;
        auto delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (!IsDropDownOpen() && delta)
        {
            auto index = navigate(delta < 0 ? Key::Down : Key::Up, SelectedIndex());
            if (index >= 0) select_only(index);
        }
        args.Handled(true);
    }
}

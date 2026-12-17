// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_PASSWORDBOXTEMPLATE)
    PasswordBox::Visual PasswordBox::default_content()
    {
        Controls::Grid face;
        Controls::TextBox input;
        input.Name(L"PasswordInput");
        face.Children().Append(input);
        Primitives::ToggleButton reveal;
        reveal.Name(L"RevealButton");
        reveal.Width(30);
        reveal.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        reveal.IsTabStop(false);
        reveal.ClickMode(Controls::ClickMode::Press);
        Controls::TextBlock glyph;
        glyph.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
        glyph.Text(L"\xf78d");
        reveal.Content(glyph);
        face.Children().Append(reveal);
        auto layout = text_entry::layout(face);
        stack = layout;
        return layout;
    }

    void PasswordBox::detach()
    {
        close_peek();
        if (auto input = editor.get())
        {
            input.Paste(pasteToken);
            input.ContextMenuOpening(menuToken);
            input.UnregisterPropertyChangedCallback(Controls::TextBox::CanPasteClipboardContentProperty(), clipboardToken);
            auto impl = get_self<TextBox>(input);
            impl->reveal_password(false);
            impl->protectedInput.reset();
        }
        if (auto viewer = content.get()) viewer.Content(nullptr);
        if (auto part = button.get())
        {
            part.UnregisterPropertyChangedCallback(Button::IsPressedProperty(), pressToken);
            if (auto toggle = part.try_as<Primitives::ToggleButton>())
            {
                toggle.Checked(checkedToken);
                toggle.Unchecked(uncheckedToken);
            }
        }
        button = {};
        editor = {};
        content = {};
    }

    void PasswordBox::OnApplyTemplate()
    {
        detach();
        auto input = GetTemplateChild(L"PasswordInput").try_as<Controls::TextBox>();
        auto viewer = GetTemplateChild(L"ContentElement").try_as<Controls::ScrollViewer>();
        if (!input && viewer)
        {
            input = Controls::TextBox{};
            input.Name(L"PasswordInput");
            input.BorderThickness({});
            input.Padding({});
            input.Background(Media::SolidColorBrush({ 0, 0, 0, 0 }));
            content = viewer;
        }
        if (!input) return;
        editor = input;
        auto weak = get_weak();
        auto sink = std::make_shared<TextBox::ProtectedInput>();
        sink->replace = [weak](int32_t start, int32_t length, std::wstring_view value)
        {
            if (auto owner = weak.get()) owner->replace(start, length, value);
        };
        sink->read = [weak]() -> hstring
        {
            if (auto owner = weak.get(); owner && owner->revealed()) return owner->Password();
            return {};
        };
        get_self<TextBox>(input)->protectedInput = std::move(sink);
        input.IsTabStop(false);
        input.IsSpellCheckEnabled(false);
        input.IsTextPredictionEnabled(false);
        input.ClearUndoRedoHistory();
        Automation::AutomationProperties::SetAccessibilityView(input, Automation::Peers::AccessibilityView::Raw);
        pasteToken = input.Paste([weak](auto const&, Controls::TextControlPasteEventArgs const& args)
        {
            if (auto owner = weak.get())
                owner->raise<Controls::TextControlPasteEventHandler>(L"Microsoft.UI.Xaml.Controls.PasswordBox.Paste",
                    owner->self(), args);
        });
        menuToken = input.ContextMenuOpening([weak](auto const&, Controls::ContextMenuEventArgs const& args)
        {
            if (auto owner = weak.get())
            {
                auto source = owner->self();
                auto point = owner->editor.get().TransformToVisual(source).TransformPoint(
                    { float(args.CursorLeft()), float(args.CursorTop()) });
                auto menu = make<ContextMenuEventArgs>(source, point.X, point.Y);
                owner->raise<Controls::ContextMenuOpeningEventHandler>(
                    L"Microsoft.UI.Xaml.Controls.PasswordBox.ContextMenuOpening", source, menu);
                args.Handled(menu.Handled());
            }
        });
        clipboardToken = input.RegisterPropertyChangedCallback(Controls::TextBox::CanPasteClipboardContentProperty(),
            [weak](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                    owner->update(CanPasteClipboardContentDescriptor, Source::Inherited, box_value(owner->CanPasteClipboardContent()));
            });
        if (content.get()) viewer.Content(input);
        button = GetTemplateChild(L"RevealButton").try_as<Button>();
        if (auto part = button.get())
        {
            if (Automation::AutomationProperties::GetName(part).empty())
                Automation::AutomationProperties::SetName(part, mux::runtime::localized_string(5333, L"Show Password"));
            if (!Controls::ToolTipService::GetToolTip(part))
                Controls::ToolTipService::SetToolTip(part, box_value(mux::runtime::localized_string(5088, L"Show Password")));
            pressToken = part.RegisterPropertyChangedCallback(Button::IsPressedProperty(), [weak](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                    if (auto target = owner->button.get()) owner->pressed(target.IsPressed());
            });
            if (auto toggle = part.try_as<Primitives::ToggleButton>())
            {
                toggle.IsChecked(false);
                checkedToken = toggle.Checked([weak](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->toggled(true);
                });
                uncheckedToken = toggle.Unchecked([weak](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->toggled(false);
                });
            }
        }
        sync_editor();
        sync_mask();
    }

    void PasswordBox::sync_editor()
    {
        auto input = editor.get();
        if (!input) return;
        text_entry::labels(*this, Header(), HeaderTemplate(), Description());
        text_entry::editor_style(*this, input);
        input.InputScope(InputScope());
        input.PreventKeyboardDisplayOnProgrammaticFocus(PreventKeyboardDisplayOnProgrammaticFocus());
        input.SelectionHighlightColor(SelectionHighlightColor());
        input.TextReadingOrder(TextReadingOrder());
        input.SelectionFlyout(SelectionFlyout());
        input.ContextFlyout(ContextFlyout());
        if (auto hint = GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Controls::TextBlock>())
        {
            hint.Text(PlaceholderText());
            hint.Visibility(input.Text().empty() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        else input.PlaceholderText(PlaceholderText());
        if (auto part = button.get()) part.IsEnabled(IsEnabled());
#ifdef MUX_PRERELEASE
        if (auto layout = stack.get())
            layout.Orientation(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ?
                Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
#endif
        update_state(true);
    }

    void PasswordBox::sync_mask()
    {
        if (auto input = editor.get())
        {
            auto length = Password().size();
            text_entry::text(input, hstring(std::wstring(length, PasswordChar()[0])));
            if (auto hint = GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Controls::TextBlock>())
                hint.Visibility(length ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
            input.InvalidateArrange();
        }
    }

    bool PasswordBox::can_peek()
    {
        return IsEnabled() && PasswordRevealMode() == Mode::Peek && focused && entered && space && reveal_allowed();
    }

    bool PasswordBox::revealed()
    {
        return PasswordRevealMode() == Mode::Visible || (can_peek() && (keyboard || held || latched));
    }

    void PasswordBox::close_peek()
    {
        keyboard = held = latched = false;
        if (auto toggle = button.get().try_as<Primitives::ToggleButton>())
        {
            text_entry::Guard guard(syncingToggle);
            if (auto state = toggle.IsChecked(); state && state.Value()) toggle.IsChecked(false);
        }
    }

    void PasswordBox::pressed(bool value)
    {
        auto part = button.get();
        if (!part || part.try_as<Controls::CheckBox>()) return;
        held = value && can_peek();
        latched = false;
        if (auto toggle = part.try_as<Primitives::ToggleButton>())
        {
            // A Release-mode button toggles immediately after clearing IsPressed.
            // Prime it on press so the subsequent click cannot latch a pointer peek.
            if (part.ClickMode() == Controls::ClickMode::Release && value)
            {
                text_entry::Guard guard(syncingToggle);
                toggle.IsChecked(true);
            }
            else if (!value && part.ClickMode() != Controls::ClickMode::Release)
            {
                text_entry::Guard guard(syncingToggle);
                toggle.IsChecked(false);
            }
        }
        update_state(true);
        if (!value && focused)
            if (auto input = editor.get()) input.Focus(Xaml::FocusState::Pointer);
    }

    void PasswordBox::toggled(bool value)
    {
        if (syncingToggle || held) return;
        latched = value && can_peek();
        update_state(true);
    }

    void PasswordBox::update_state(bool transitions)
    {
        auto input = editor.get();
        if (!input) return;
        auto show = can_peek();
        if (!show) close_peek();
        get_self<TextBox>(input)->reveal_password(revealed());
        if (auto part = button.get())
        {
            part.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (!Template()) input.Margin({ 0, 0, show ? 30. : 0., 0 });
        }
        if (Template())
        {
            go_to_state(!IsEnabled() ? L"Disabled" : focused ? L"Focused" : pointerOver ? L"PointerOver" : L"Normal", transitions);
            go_to_state(show ? L"ButtonVisible" : L"ButtonCollapsed", transitions);
#ifdef MUX_PRERELEASE
            go_to_state(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ? L"LeftHeader" : L"TopHeader", transitions);
#endif
        }
    }

    PasswordBox::Size PasswordBox::ArrangeOverride(Size const& size)
    {
        auto result = Control::ArrangeOverride(size);
        auto fits = size.Width > 5 * (FontSize() > 0 ? FontSize() : 14.);
        if (space != fits)
        {
            space = fits;
            update_state(true);
        }
        return result;
    }

    void PasswordBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        if (!focused) entered = false;
        focused = true;
        if (args.OriginalSource() == self())
            if (auto input = editor.get()) input.Focus(FocusState());
        update_state(true);
    }

    void PasswordBox::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        if (text_entry::focus_moved_within(*this, args)) return;
        focused = entered = false;
        update_state(true);
    }

    void PasswordBox::changing_root(bool live)
    {
        if (!live)
        {
            focused = entered = pointerOver = false;
            update_state(false);
        }
        Control::changing_root(live);
    }

    void PasswordBox::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!args.Handled() && args.Key() == Key::F8 && (args.KeyStatus().IsMenuKeyDown || (GetKeyState(VK_MENU) & 0x8000)) && can_peek())
        {
            keyboard = true;
            update_state(true);
            args.Handled(true);
        }
    }

    void PasswordBox::OnKeyUp(Input::KeyRoutedEventArgs const& args)
    {
        if (keyboard && args.Key() == Key::F8)
        {
            keyboard = false;
            update_state(true);
            args.Handled(true);
        }
    }

    void PasswordBox::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        pointerOver = true;
        update_state(true);
    }

    void PasswordBox::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        pointerOver = false;
        update_state(true);
    }
#else
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBoxPasswordChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PasswordBoxAutomationPeer/PasswordBoxAutomationPeer.h"
#include <dpapi.h>
#include <UIAutomation.h>

#pragma comment(lib, "crypt32.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace foundation = winrt::Windows::Foundation;

        struct Wipe
        {
            std::vector<wchar_t>& buffer;
            ~Wipe() { if (!buffer.empty()) SecureZeroMemory(buffer.data(), buffer.size() * sizeof(wchar_t)); }
        };

        // Preserve the projected IReference<String> and IPropertyValue contracts without
        // retaining a plaintext HSTRING in the local dependency property store.
        struct PasswordValue : winrt::impl::reference_producer<PasswordValue, hstring,
            foundation::IReference<hstring>, false>
        {
            explicit PasswordValue(std::wstring_view value) : length(uint32_t(value.size()))
            {
                if (value.empty()) return;
                constexpr size_t block = CRYPTPROTECTMEMORY_BLOCK_SIZE / sizeof(wchar_t);
                if (value.size() > (MAXDWORD / sizeof(wchar_t)) - block) throw hresult_invalid_argument();
                storage.resize(((value.size() + block - 1) / block) * block);
                std::copy(value.begin(), value.end(), storage.begin());
                if (!CryptProtectMemory(storage.data(), bytes(), CRYPTPROTECTMEMORY_SAME_PROCESS))
                {
                    auto error = GetLastError();
                    SecureZeroMemory(storage.data(), bytes());
                    throw_hresult(HRESULT_FROM_WIN32(error));
                }
            }
            hstring Value() const
            {
                if (storage.empty()) return {};
                auto clear = storage;
                Wipe wipe{ clear };
                check_bool(CryptUnprotectMemory(clear.data(), bytes(), CRYPTPROTECTMEMORY_SAME_PROCESS));
                return hstring(clear.data(), length);
            }
            foundation::IInspectable create_property_value() const
            {
                return foundation::PropertyValue::CreateString(Value());
            }
            template<typename T> T get_as() const
            {
                if constexpr (std::is_same_v<T, hstring>) return Value();
                else throw hresult_error(DISP_E_TYPEMISMATCH);
            }
            template<typename T> void get_as(com_array<T>&) const { throw hresult_error(DISP_E_TYPEMISMATCH); }
        private:
            DWORD bytes() const { return DWORD(storage.size() * sizeof(wchar_t)); }
            uint32_t length{};
            std::vector<wchar_t> storage;
        };
    }

    PasswordBox::Object PasswordBox::protect(std::wstring_view text)
    {
        Object value = make<PasswordValue>(text);
        protectedValue = value;
        return value;
    }

    void PasswordBox::Password(hstring const& value)
    {
        tracking.check_thread();
        SetValue(PasswordProperty(), protect(value));
    }

    void PasswordBox::protect_local()
    {
        auto local = ReadLocalValue(PasswordProperty());
        if (local != mux::runtime::unset_value() && local != protectedValue.get())
        {
            // A direct SetValue or binding may have supplied a regular boxed string.
            // Equal strings change storage without issuing a second property notification.
            update(PasswordDescriptor, Source::Local, protect(unbox_value<hstring>(local)));
        }
    }

    void PasswordBox::local_write(Property const& key, bool clear)
    {
        if (!clear && &key == &PasswordDescriptor) protect_local();
        Control::local_write(key, clear);
    }

    void PasswordBox::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &MaxLengthDescriptor && unbox_value<int32_t>(next) < 0) throw hresult_invalid_argument();
        if (&key == &PasswordCharDescriptor)
        {
            auto mask = unbox_value<hstring>(next);
            if (mask.size() != 1 || !mask[0]) throw hresult_invalid_argument();
        }
    }

    void PasswordBox::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) detach();
        ValidationBase::replaced(key, old, next);
        if (&key == &PasswordDescriptor)
        {
            protect_local();
            if (unbox_value<hstring>(next).empty()) entered = false;
            else if (unbox_value<hstring>(old).empty()) entered = focused;
            if (!held) close_peek();
            sync_mask();
            auto sender = self().as<Controls::PasswordBox>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::PasswordBox, Controls::PasswordBoxPasswordChangingEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.PasswordBox.PasswordChanging", sender, make<PasswordBoxPasswordChangingEventArgs>(true));
            auto args = make_self<Xaml::implementation::RoutedEventArgs>();
            args->original.set(sender);
            queue_event<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.PasswordBox.PasswordChanged",
                sender, args.as<Xaml::RoutedEventArgs>());
            update_state(true);
            validate_input();
            return;
        }
        if (&key == &IsPasswordRevealButtonEnabledDescriptor || &key == &PasswordRevealModeDescriptor)
        {
            if (syncingMode) return;
            text_entry::Guard guard(syncingMode);
            if (&key == &IsPasswordRevealButtonEnabledDescriptor)
                update(PasswordRevealModeDescriptor, Source::Local, box_value(unbox_value<bool>(next) ? Mode::Peek : Mode::Hidden));
            else
                update(IsPasswordRevealButtonEnabledDescriptor, Source::Local, box_value(PasswordRevealMode() == Mode::Peek));
            close_peek();
            update_state(true);
        }
        else if (&key == &PasswordCharDescriptor) sync_mask();
        else if (&key != &CanPasteClipboardContentDescriptor) sync_editor();
    }

    void PasswordBox::replace(int32_t start, int32_t length, std::wstring_view insertion)
    {
        if (!IsEnabled()) return;
        auto value = Password();
        auto size = int32_t(value.size());
        start = std::clamp(start, 0, size);
        auto end = start + std::clamp(length, 0, size - start);
        auto split = [&](int32_t index)
        {
            return index > 0 && index < size && IS_HIGH_SURROGATE(value[index - 1]) && IS_LOW_SURROGATE(value[index]);
        };
        if (split(start)) start += length ? -1 : 1;
        if (split(end)) ++end;
        auto stop = insertion.find_first_of(L"\r\n\0", 0, 3);
        if (stop == 0) return;
        insertion = insertion.substr(0, stop);
        if (auto limit = MaxLength(); limit > 0 && !insertion.empty())
        {
            auto room = std::max(0, limit - (size - (end - start)));
            if (insertion.size() > size_t(room))
            {
                insertion = insertion.substr(0, room);
                if (!insertion.empty() && IS_HIGH_SURROGATE(insertion.back())) insertion.remove_suffix(1);
                if (insertion.empty()) return;
            }
        }
        auto caret = start + int32_t(insertion.size());
        std::vector<wchar_t> text(size_t(caret) + (size - end));
        Wipe wipe{ text };
        auto out = std::copy_n(value.data(), start, text.begin());
        out = std::copy(insertion.begin(), insertion.end(), out);
        std::copy(value.data() + end, value.data() + size, out);
        auto changed = protect(text.empty() ? std::wstring_view{} : std::wstring_view(text.data(), text.size()));
        update(PasswordDescriptor, Source::Local, changed);
        if (auto input = editor.get(); input && GetValue(PasswordProperty()) == changed)
            input.Select(caret, 0);
    }

    bool PasswordBox::CanPasteClipboardContent()
    {
        tracking.check_thread();
        if (auto input = editor.get()) return input.CanPasteClipboardContent();
        namespace transfer = winrt::Windows::ApplicationModel::DataTransfer;
        try { return transfer::Clipboard::GetContent().Contains(transfer::StandardDataFormats::Text()); }
        catch (hresult_error const&) { return false; }
    }

    void PasswordBox::SelectAll()
    {
        ApplyTemplate();
        if (auto input = editor.get()) input.SelectAll();
    }

    void PasswordBox::PasteFromClipboard()
    {
        ApplyTemplate();
        if (auto input = editor.get()) input.PasteFromClipboard();
    }

    PasswordBox::Peer PasswordBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::PasswordBoxAutomationPeer(self().as<Controls::PasswordBox>());
    }

    hstring PasswordBox::DefaultPasswordChar() { return L"\x25cf"; }

    PasswordBox::Mode PasswordBox::DefaultPasswordRevealMode() { return Mode::Peek; }

    bool PasswordBox::DefaultIsPasswordRevealButtonEnabled() { return true; }

    Xaml::TextReadingOrder PasswordBox::DefaultTextReadingOrder() { return Xaml::TextReadingOrder::DetectFromContent; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_PASSWORDBOX
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PasswordBoxAutomationPeer/PasswordBoxAutomationPeer.cpp"
#undef WINUI_XAML_PASSWORDBOX
}

#endif

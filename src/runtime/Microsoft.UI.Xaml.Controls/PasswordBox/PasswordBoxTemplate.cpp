// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContextMenuEventArgs/ContextMenuEventArgs.mux.h"
#include "runtime/winrt/Host.h"

#pragma comment(lib, "advapi32.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;

    namespace
    {
        bool reveal_allowed()
        {
            static const bool allowed = []
            {
                constexpr auto path = L"SOFTWARE\\Policies\\Microsoft\\Windows\\CredUI";
                HKEY key{};
                if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) != ERROR_SUCCESS &&
                    RegOpenKeyExW(HKEY_CURRENT_USER, path, 0, KEY_READ, &key) != ERROR_SUCCESS) return true;
                DWORD disabled{}, size = sizeof(disabled);
                auto result = RegGetValueW(key, nullptr, L"DisablePasswordReveal", RRF_RT_REG_DWORD, nullptr, &disabled, &size);
                RegCloseKey(key);
                return result != ERROR_SUCCESS || !disabled;
            }();
            return allowed;
        }
    }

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
}

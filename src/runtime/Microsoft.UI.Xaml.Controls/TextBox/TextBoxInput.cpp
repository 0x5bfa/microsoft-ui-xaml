// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContextMenuEventArgs/ContextMenuEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextControlCopyingToClipboardEventArgs/TextControlCopyingToClipboardEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextControlCuttingToClipboardEventArgs/TextControlCuttingToClipboardEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextControlPasteEventArgs/TextControlPasteEventArgs.mux.h"
#include <imm.h>
#include <cwctype>
#include <inputpaneinterop.h>
#include <winrt/Windows.UI.ViewManagement.h>

#pragma comment(lib, "imm32.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace transfer = winrt::Windows::ApplicationModel::DataTransfer;
    using mux::runtime::Key;

    namespace
    {
        void show_input_pane(HWND window)
        {
            if (!window) return;
            using Pane = winrt::Windows::UI::ViewManagement::InputPane;
            if (auto factory = try_get_activation_factory<Pane, ::IInputPaneInterop>())
            {
                Pane pane{ nullptr };
                if (SUCCEEDED(factory->GetForWindow(GetAncestor(window, GA_ROOT), guid_of<Pane>(), put_abi(pane))) && pane)
                    pane.TryShow();
            }
        }

        int32_t boundary(std::wstring_view text, int32_t pos, bool forward, bool word)
        {
            auto length = int32_t(text.size());
            pos = std::clamp(pos, 0, length);
            auto pair = [&]
            {
                return pos > 0 && pos < length &&
                    ((IS_HIGH_SURROGATE(text[pos - 1]) && IS_LOW_SURROGATE(text[pos])) ||
                     (text[pos - 1] == L'\r' && text[pos] == L'\n'));
            };
            if (forward && pos < length)
            {
                ++pos;
                if (pair()) ++pos;
                if (word)
                {
                    while (pos < length && !iswspace(text[pos - 1]) && !iswspace(text[pos])) ++pos;
                    while (pos < length && iswspace(text[pos])) ++pos;
                }
            }
            else if (!forward && pos > 0)
            {
                --pos;
                if (pair()) --pos;
                if (word)
                {
                    while (pos > 0 && iswspace(text[pos])) --pos;
                    while (pos > 0 && !iswspace(text[pos - 1])) --pos;
                }
            }
            return pos;
        }
    }

    void TextBox::OnGotFocus(Xaml::RoutedEventArgs const&)
    {
        attach_input();
        proofingValid = false;
        if (FocusState() == Xaml::FocusState::Programmatic && !PreventKeyboardDisplayOnProgrammaticFocus() &&
            !IsReadOnly() && (GetSystemMetrics(SM_DIGITIZER) & NID_INTEGRATED_TOUCH))
            show_input_pane(inputWindow);
        reveal = true;
        refresh_selection();
        update_state(true);
        update(CanPasteClipboardContentDescriptor, Source::Inherited, box_value(CanPasteClipboardContent()));
    }

    void TextBox::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        detach_input();
        end_composition();
        proofingValid = false;
        candidate_changed(false);
        surrogate = 0;
        refresh_selection();
        update_state(true);
    }

    void TextBox::OnCharacterReceived(Input::CharacterReceivedRoutedEventArgs const& args)
    {
        if (args.Handled() || IsReadOnly() || !IsEnabled()) return;
        auto ch = wchar_t(args.Character());
        if (ch < 32 || ch == 127) return;
        args.Handled(true);
        if (IS_HIGH_SURROGATE(ch)) { surrogate = ch; return; }
        wchar_t chars[]{ std::exchange(surrogate, wchar_t{}), ch };
        bool pair = IS_LOW_SURROGATE(ch);
        if (pair && !chars[0]) return;
        replace(SelectionStart(), SelectionLength(), std::wstring_view(chars + !pair, pair ? 2 : 1), true);
    }

    void TextBox::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !IsEnabled() || composition || (GetKeyState(VK_MENU) & 0x8000)) return;
        auto key = args.Key();
        bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        auto text = Text();
        auto start = SelectionStart(), length = SelectionLength();
        auto end = int32_t(text.size());
        if (ctrl && key == Key::A) SelectAll();
        else if (ctrl && (key == Key::C || key == Key::Insert)) CopySelectionToClipboard();
        else if ((ctrl && key == Key::V) || (shift && key == Key::Insert)) PasteFromClipboard();
        else if ((ctrl && key == Key::X) || (shift && key == Key::Delete && length)) CutSelectionToClipboard();
        else if (ctrl && (key == Key::Y || (shift && key == Key::Z))) Redo();
        else if (ctrl && key == Key::Z) Undo();
        else if (key == Key::Back || key == Key::Delete)
        {
            if (!length)
            {
                auto target = boundary(text, caret, key == Key::Delete, ctrl);
                start = std::min(caret, target);
                length = std::abs(caret - target);
            }
            if (length) replace(start, length, {}, true);
        }
        else if (key == Key::Enter && AcceptsReturn()) replace(start, length, L"\r", true);
        else if (key == Key::Left || key == Key::Right)
        {
            bool forward = (key == Key::Right) != (display().FlowDirection() == Xaml::FlowDirection::RightToLeft);
            auto target = !shift && length ? start + (forward ? length : 0) : boundary(text, caret, forward, ctrl);
            select(shift ? anchor : target, target);
        }
        else if (key == Key::Home || key == Key::End || key == Key::Up || key == Key::Down)
        {
            bool vertical = key == Key::Up || key == Key::Down;
            if (vertical && !AcceptsReturn() && TextWrapping() == Xaml::TextWrapping::NoWrap) return;
            auto r = character(caret, false);
            int32_t target{};
            if (vertical) target = hit({ r.X, r.Y + r.Height * (key == Key::Up ? -.5f : 1.5f) });
            else if (ctrl) target = key == Key::Home ? 0 : end;
            else target = hit({ key == Key::Home ? -1.e7f : 1.e7f, r.Y + r.Height * .5f });
            select(shift ? anchor : target, target);
        }
        else if (key == Key::Application || (shift && key == Key::F10))
        {
            auto r = character(caret, false);
            context_menu({ r.X, r.Y + r.Height });
        }
        else return;
        args.Handled(true);
    }

    void TextBox::OnPointerEntered(PointerArgs const&)
    {
        pointerOver = true;
        update_state(true);
    }

    void TextBox::OnPointerExited(PointerArgs const&)
    {
        pointerOver = false;
        update_state(true);
    }

    void TextBox::changing_root(bool live)
    {
        if (!live)
        {
            blink(false);
            detach_input();
            pointer.reset();
            pointerOver = false;
        }
        Control::changing_root(live);
    }

    void TextBox::OnPointerPressed(PointerArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto pt = args.GetCurrentPoint(self());
        bool touch = pt.PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        if (!touch && !pt.Properties().IsLeftButtonPressed()) return;
        Focus(Xaml::FocusState::Pointer);
        if (touch && !IsReadOnly()) show_input_pane(inputWindow);
        auto index = hit(pt.Position());
        select(GetKeyState(VK_SHIFT) & 0x8000 ? anchor : index, index);
        if (CapturePointer(args.Pointer())) pointer = args.Pointer().PointerId();
        args.Handled(true);
    }

    void TextBox::OnPointerMoved(PointerArgs const& args)
    {
        if (pointer != args.Pointer().PointerId()) return;
        select(anchor, hit(args.GetCurrentPoint(self()).Position()));
        args.Handled(true);
    }

    void TextBox::OnPointerReleased(PointerArgs const& args)
    {
        if (pointer != args.Pointer().PointerId()) return;
        pointer.reset();
        ReleasePointerCapture(args.Pointer());
        if (SelectionLength() && args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch)
            if (auto flyout = SelectionFlyout())
            {
                auto rich = richInput ? richInput->owner.get() : nullptr;
                flyout.ShowAt(rich ? rich.as<Xaml::FrameworkElement>() : element());
            }
        args.Handled(true);
    }

    void TextBox::OnPointerCaptureLost(PointerArgs const& args)
    {
        if (pointer == args.Pointer().PointerId()) pointer.reset();
    }

    void TextBox::OnDoubleTapped(Input::DoubleTappedRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto text = Text();
        auto first = hit(args.GetPosition(self())), last = first;
        while (first > 0 && !iswspace(text[first - 1])) --first;
        while (last < int32_t(text.size()) && !iswspace(text[last])) ++last;
        select(first, last);
        args.Handled(true);
    }

    void TextBox::OnRightTapped(Input::RightTappedRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        Focus(Xaml::FocusState::Pointer);
        auto pt = args.GetPosition(self());
        auto index = hit(pt);
        if (index < SelectionStart() || index > SelectionStart() + SelectionLength()) select(index, index);
        context_menu(pt);
        args.Handled(true);
    }

    void TextBox::context_menu(Point point)
    {
        auto args = make<ContextMenuEventArgs>(self(), point.X, point.Y);
        raise<Controls::ContextMenuOpeningEventHandler>(
            L"Microsoft.UI.Xaml.Controls.TextBox.ContextMenuOpening", self(), args);
        if (args.Handled()) return;
        if (auto custom = ContextFlyout()) { custom.ShowAt(element()); return; }
        if (auto custom = SelectionFlyout()) { custom.ShowAt(element()); return; }
        Controls::MenuFlyout menu;
        if (!protectedInput && IsSpellCheckEnabled() && !IsReadOnly())
        {
            populate_proofing(menu);
            if (menu.Items().Size()) menu.Items().Append(Controls::MenuFlyoutSeparator{});
        }
        auto add = [&](hstring label, bool enabled, void (TextBox::*command)())
        {
            Controls::MenuFlyoutItem item;
            item.Text(label);
            item.IsEnabled(enabled);
            item.Click([weak = get_weak(), command](auto const&, auto const&)
            {
                if (auto owner = weak.get()) (owner.get()->*command)();
            });
            menu.Items().Append(item);
        };
        if (!protectedInput)
        {
            if (!IsReadOnly()) add(mux::runtime::localized_string(5037, L"Undo"), CanUndo(), &TextBox::Undo);
            if (!IsReadOnly()) add(mux::runtime::localized_string(5038, L"Redo"), CanRedo(), &TextBox::Redo);
            if (!IsReadOnly()) add(mux::runtime::localized_string(5034, L"Cut"), SelectionLength() > 0, &TextBox::CutSelectionToClipboard);
            add(mux::runtime::localized_string(5035, L"Copy"), SelectionLength() > 0, &TextBox::CopySelectionToClipboard);
        }
        if (!IsReadOnly()) add(mux::runtime::localized_string(5036, L"Paste"), CanPasteClipboardContent(), &TextBox::PasteFromClipboard);
        add(mux::runtime::localized_string(5039, L"Select All"), !Text().empty(), &TextBox::SelectAll);
        menu.ShowAt(self(), point);
    }

    void TextBox::copy(bool cut)
    {
        if (protectedInput || !SelectionLength() || (cut && IsReadOnly())) return;
        auto sender = self().as<Controls::TextBox>();
        if (cut)
        {
            auto args = make<TextControlCuttingToClipboardEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Controls::TextControlCuttingToClipboardEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.CuttingToClipboard", sender, args);
            if (args.Handled()) return;
        }
        else
        {
            auto args = make<TextControlCopyingToClipboardEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Controls::TextControlCopyingToClipboardEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.CopyingToClipboard", sender, args);
            if (args.Handled()) return;
        }
        transfer::DataPackage package;
        package.SetText(SelectedText());
        transfer::Clipboard::SetContent(package);
        if (cut) replace(SelectionStart(), SelectionLength(), {}, true);
        update(CanPasteClipboardContentDescriptor, Source::Inherited, box_value(CanPasteClipboardContent()));
    }

    void TextBox::CopySelectionToClipboard() { copy(false); }
    void TextBox::CutSelectionToClipboard() { copy(true); }

    bool TextBox::CanPasteClipboardContent()
    {
        if (IsReadOnly()) return false;
        try { return transfer::Clipboard::GetContent().Contains(transfer::StandardDataFormats::Text()); }
        catch (hresult_error const&) { return false; }
    }

    void TextBox::PasteFromClipboard()
    {
        if (IsReadOnly()) return;
        auto target = protectedInput;
        auto args = make<TextControlPasteEventArgs>();
        raise<Controls::TextControlPasteEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBox.Paste", self(), args);
        if (args.Handled() || !CanPasteClipboardContent()) return;
        auto operation = transfer::Clipboard::GetContent().GetTextAsync();
        auto queue = DispatcherQueue();
        auto paste = [weak = get_weak(), target](hstring const& value)
        {
            // A template change may have detached or reassigned this editor during the read.
            if (auto owner = weak.get(); owner && owner->protectedInput == target)
                owner->replace(owner->SelectionStart(), owner->SelectionLength(), value, true);
        };
        if (operation.Status() == winrt::Windows::Foundation::AsyncStatus::Completed) paste(operation.GetResults());
        else operation.Completed([queue, paste](auto const& result, auto status)
        {
            if (status != winrt::Windows::Foundation::AsyncStatus::Completed) return;
            auto value = result.GetResults();
            if (queue) queue.TryEnqueue([paste, value] { paste(value); });
        });
    }

    winrt::Windows::Foundation::IAsyncOperation<TextBox::Strings> TextBox::GetLinguisticAlternativesAsync()
    {
        auto alternatives = single_threaded_vector<hstring>();
        auto window = host() ? host()->window : nullptr;
        auto value = SelectedText();
        if (value.empty()) value = Text();
        if (window && !value.empty())
        {
            auto context = ImmGetContext(window);
            if (context)
            {
                struct Release { HWND hwnd; HIMC imc; ~Release() { ImmReleaseContext(hwnd, imc); } } release{ window, context };
                auto locale = GetKeyboardLayout(0);
                auto size = ImmGetConversionListW(locale, context, value.c_str(), nullptr, 0, GCL_CONVERSION);
                if (size)
                {
                    std::vector<BYTE> buffer(size);
                    auto list = reinterpret_cast<CANDIDATELIST*>(buffer.data());
                    if (ImmGetConversionListW(locale, context, value.c_str(), list, size, GCL_CONVERSION))
                        for (DWORD i = 0; i < list->dwCount; ++i)
                            alternatives.Append(hstring(reinterpret_cast<wchar_t const*>(buffer.data() + list->dwOffset[i])));
                }
            }
        }
        co_return alternatives.GetView();
    }
}

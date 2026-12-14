// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PasswordBox/PasswordBoxPasswordChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/PasswordBoxAutomationPeer/PasswordBoxAutomationPeer.mux.h"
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
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring PasswordBoxAutomationPeer::GetAcceleratorKeyCore()
    {
        auto key = FrameworkElementAutomationPeer::GetAcceleratorKeyCore();
        if (auto box = Owner().try_as<Controls::PasswordBox>(); box && key.empty() &&
            box.PasswordRevealMode() == Controls::PasswordRevealMode::Peek)
            key = mux::runtime::localized_string(5334, L"ALT F8 to show password");
        return key;
    }

    hstring PasswordBoxAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto box = Owner().try_as<Controls::PasswordBox>(); box && name.empty())
            name = mux::runtime::item_text(box.Header());
        return name;
    }

    hstring PasswordBoxAutomationPeer::GetHelpTextCore()
    {
        auto help = FrameworkElementAutomationPeer::GetHelpTextCore();
        if (auto box = Owner().try_as<Controls::PasswordBox>(); box && help.empty())
        {
            help = mux::runtime::item_text(box.Description());
            if (help.empty()) help = box.PlaceholderText();
        }
        return help;
    }

    hstring PasswordBoxAutomationPeer::Value()
    {
        throw hresult_error(HRESULT(UIA_E_INVALIDOPERATION));
    }

    void PasswordBoxAutomationPeer::SetValue(hstring const& value)
    {
        auto box = Owner().try_as<Controls::PasswordBox>();
        if (!box) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        if (!box.IsEnabled()) throw hresult_error(UIA_E_ELEMENTNOTENABLED);
        box.Password(value);
    }
}

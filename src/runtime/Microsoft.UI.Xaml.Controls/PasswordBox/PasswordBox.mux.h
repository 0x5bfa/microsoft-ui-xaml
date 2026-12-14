// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PasswordBox.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PasswordBox : validation::InputControl<Controls::PasswordBox,
        generated::PasswordBoxT<PasswordBox, Controls::IInputValidationControl, Controls::IInputValidationControl2>, 462, 2309>
    {
        using Mode = Controls::PasswordRevealMode;
        using Button = Primitives::ButtonBase;
        static hstring DefaultPasswordChar() { return L"\x25cf"; }
        static Mode DefaultPasswordRevealMode() { return Mode::Peek; }
        static bool DefaultIsPasswordRevealButtonEnabled() { return true; }
        static auto DefaultTextReadingOrder() { return Xaml::TextReadingOrder::DetectFromContent; }

        using ValidationBase::Password;
        void Password(hstring const&);
        bool CanPasteClipboardContent();
        void SelectAll();
        void PasteFromClipboard();
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        Size ArrangeOverride(Size const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void local_write(Property const&, bool) override;
        void update_state(bool) override;
        void changing_root(bool) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
    private:
        Object protect(std::wstring_view);
        void protect_local();
        void replace(int32_t, int32_t, std::wstring_view);
        void detach();
        void sync_editor();
        void sync_mask();
        bool can_peek();
        bool revealed();
        void close_peek();
        void pressed(bool);
        void toggled(bool);
        weak_ref<Object> protectedValue;
        weak_ref<Controls::TextBox> editor;
        weak_ref<Controls::ScrollViewer> content;
        weak_ref<Controls::StackPanel> stack;
        weak_ref<Button> button;
        event_token pasteToken{}, menuToken{}, checkedToken{}, uncheckedToken{};
        int64_t pressToken{}, clipboardToken{};
        bool syncingMode{}, focused{}, pointerOver{}, entered{}, space{}, keyboard{}, held{}, latched{}, syncingToggle{};
    };
}

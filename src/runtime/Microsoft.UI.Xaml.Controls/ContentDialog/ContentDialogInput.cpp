// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ProcessKeyboardAcceleratorEventArgs/ProcessKeyboardAcceleratorEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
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
}

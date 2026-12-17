// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ButtonInteractionInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ButtonInteractionInvokedEventArgs::ButtonInteractionInvokedEventArgs(UI::Xaml::UIElement const& value) { target.set(value); }

    UI::Xaml::UIElement ButtonInteractionInvokedEventArgs::Target() { return target.get(); }
}

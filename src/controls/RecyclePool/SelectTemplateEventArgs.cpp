// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SelectTemplateEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SelectTemplateEventArgs::SelectTemplateEventArgs(IInspectable const& data, Xaml::UIElement const& parent)
    {
            context.set(data);
            owner.set(parent);
        }

    winrt::Windows::Foundation::IInspectable SelectTemplateEventArgs::DataContext() { return context.get(); }

    Xaml::UIElement SelectTemplateEventArgs::Owner() { return owner.get(); }

    hstring SelectTemplateEventArgs::TemplateKey() { return key; }

    void SelectTemplateEventArgs::TemplateKey(hstring const& value) { key = value; }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Markup.MarkupExtension.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    winrt::Windows::Foundation::IInspectable MarkupExtension::ProvideValue() { return nullptr; }

    winrt::Windows::Foundation::IInspectable MarkupExtension::ProvideValue(Xaml::IXamlServiceProvider const&) { return overridable().ProvideValue(); }
}

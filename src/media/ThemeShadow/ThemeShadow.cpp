// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.ThemeShadow.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Xaml::UIElementWeakCollection ThemeShadow::Receivers()
    {
            if (!receivers.get()) receivers.set(make<Xaml::implementation::UIElementWeakCollection>());
            return receivers.get();
        }
}

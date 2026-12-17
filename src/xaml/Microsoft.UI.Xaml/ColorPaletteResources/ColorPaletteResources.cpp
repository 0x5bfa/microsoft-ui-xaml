// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ColorPaletteResources.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void ColorPaletteResources::set_color(hstring const& name, Value const& value)
    {
            auto key = box_value(name);
            if (value) Insert(key, value);
            else if (items.contains(Key{ name }) || deferred.contains(Key{ name })) Remove(key);
        }
}

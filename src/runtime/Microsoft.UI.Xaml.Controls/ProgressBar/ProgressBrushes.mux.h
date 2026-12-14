// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // The built-in template can be used before the application's theme dictionaries
    // are loaded. Keep its brushes below explicit style setters and local values.
    struct ProgressBrushes
    {
        using Color = winrt::Windows::UI::Color;
        Control& owner;
        bool dark;
        explicit ProgressBrushes(Control& control) : owner(control), dark(owner.ActualTheme() == Xaml::ElementTheme::Dark) {}

        void set(Control::Property const& key, hstring const& name, Color light, Color night)
        {
            Media::Brush brush{ nullptr };
            if (auto value = owner.resource(name)) brush = value->try_as<Media::Brush>();
            if (!brush) brush = Media::SolidColorBrush(dark ? night : light);
            owner.update(key, Control::Source::Inherited, brush);
        }
    };
}

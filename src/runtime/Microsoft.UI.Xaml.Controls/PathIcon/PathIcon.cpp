// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PathIcon/PathIcon.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void PathIcon::prepare()
    {
        IconElement::prepare();
        if (!child.get())
        {
            // Apps deriving from PathIcon can replace the contents of this
            // transparent Grid. Only install the original Path once.
            Controls::Grid grid;
            grid.Background(Media::SolidColorBrush({ 0, 0, 0, 0 }));
            Shapes::Path value;
            value.HorizontalAlignment(Xaml::HorizontalAlignment::Stretch);
            value.VerticalAlignment(Xaml::VerticalAlignment::Stretch);
            grid.Children().Append(value);
            path = value;
            set_child(grid);
        }
        sync_path();
    }

    Media::Brush PathIcon::effective_foreground()
    {
        if (auto brush = Foreground()) return brush;
        for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
        {
            if (auto control = parent.try_as<Controls::Control>())
                if (auto brush = control.Foreground()) return brush;
        }
        if (auto value = resource(L"TextFillColorPrimaryBrush"))
            if (auto brush = value->try_as<Media::Brush>()) return brush;

        uint8_t channel = ActualTheme() == Xaml::ElementTheme::Dark ? 255 : 0;
        winrt::Windows::UI::Color color{ 255, channel, channel, channel };
        auto brush = fallback.get();
        if (!brush || brush.Color() != color)
        {
            brush = Media::SolidColorBrush(color);
            fallback.set(brush);
        }
        return brush;
    }

    void PathIcon::sync_path()
    {
        if (auto value = path.get(); value && node(value).visual_parent() == child.get())
        {
            auto data = Data();
            if (value.Data() != data) value.Data(data);
            auto brush = effective_foreground();
            if (value.Fill() != brush) value.Fill(brush);
        }
    }

    void PathIcon::replaced(Property const& key, Object const& old, Object const& next)
    {
        IconElement::replaced(key, old, next);
        if (&key == &DataDescriptor || &key == &ForegroundDescriptor || &key == &ActualThemeDescriptor)
            sync_path();
    }
}

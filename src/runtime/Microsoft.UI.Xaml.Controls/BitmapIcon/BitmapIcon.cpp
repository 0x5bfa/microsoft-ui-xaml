// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BitmapIcon/BitmapIcon.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BitmapIconSource/BitmapIconSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Image/Image.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void BitmapIcon::prepare()
    {
        IconElement::prepare();
        auto image = child.get().try_as<Controls::Image>();
        if (!image)
        {
            image = Controls::Image();
            image.Source(Media::Imaging::BitmapImage());
            set_child(image);
        }
        auto brush = Foreground();
        if (ShowAsMonochrome() && !brush) brush = Media::SolidColorBrush({ 255, 0, 0, 0 });
        get_self<Image>(image)->tint.set(ShowAsMonochrome() ? brush : nullptr);
        image.Source().as<Media::Imaging::BitmapImage>().UriSource(UriSource());
    }

    BitmapIconSource::Identifier BitmapIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == UriSourceProperty()) return Controls::BitmapIcon::UriSourceProperty();
        if (key == ShowAsMonochromeProperty()) return Controls::BitmapIcon::ShowAsMonochromeProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
}

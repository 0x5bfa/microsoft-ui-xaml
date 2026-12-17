// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_BITMAPICON)
    BitmapIconSource::Identifier BitmapIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == UriSourceProperty()) return Controls::BitmapIcon::UriSourceProperty();
        if (key == ShowAsMonochromeProperty()) return Controls::BitmapIcon::ShowAsMonochromeProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
#else
#include "Controls.BitmapIconSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool BitmapIconSource::DefaultShowAsMonochrome() { return true; }

    Controls::IconElement BitmapIconSource::CreateIconElementCore() { return Controls::BitmapIcon(); }
}
#endif

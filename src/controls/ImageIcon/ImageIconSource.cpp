// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    ImageIconSource::Identifier ImageIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == ImageSourceProperty()) return Controls::ImageIcon::SourceProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
#else
#include "Controls.ImageIconSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::IconElement ImageIconSource::CreateIconElementCore() { return Controls::ImageIcon(); }
}
#endif

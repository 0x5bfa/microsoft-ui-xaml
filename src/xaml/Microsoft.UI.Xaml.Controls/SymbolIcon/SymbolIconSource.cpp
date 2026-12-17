// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    SymbolIconSource::Identifier SymbolIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        if (key == SymbolProperty()) return Controls::SymbolIcon::SymbolProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
#else
#include "Controls.SymbolIconSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::IconElement SymbolIconSource::CreateIconElementCore() { return Controls::SymbolIcon(); }
}
#endif

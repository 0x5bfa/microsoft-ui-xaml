// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/FontIcon/FontIconSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls/IconElement/IconElement.h"
#include "xaml/Microsoft.UI.Xaml.Controls/IconSource/IconSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Controls::IconElement IconSource::CreateIconElement()
    {
        auto icon = overridable().CreateIconElementCore();
        if (!icon) return nullptr;
        auto owner = get_strong().as<Controls::IconSource>();
        for (auto key : properties)
        {
            if (key->attached || !key->applies(owner)) continue;
            auto source = property(*key);
            if (auto target = overridable().GetIconElementPropertyCore(source))
                icon.SetValue(target, GetValue(source));
        }
        icons.emplace_back(icon);
        return icon;
    }

    IconSource::Identifier IconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        return key == ForegroundProperty() ? Controls::IconElement::ForegroundProperty() : nullptr;
    }

#define WINUI_XAML_ICONSOURCE
#include "xaml/Microsoft.UI.Xaml.Controls/FontIcon/FontIconSource.cpp"
#undef WINUI_XAML_ICONSOURCE

    void IconSource::replaced(Property const& key, Object const&, Object const& value)
    {
        std::erase_if(icons, [](auto const& weak) { return !weak.get(); });
        if (icons.empty()) return;
        if (auto target = overridable().GetIconElementPropertyCore(property(key)))
        {
            auto snapshot = icons;
            for (auto& weak : snapshot) if (auto icon = weak.get()) icon.SetValue(target, value);
        }
    }

    Controls::IconElement IconSource::CreateIconElementCore() { return nullptr; }
}

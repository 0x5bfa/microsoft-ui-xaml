// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ShadowReceivers.h"
#include "ThemeShadow.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    static void check_receiver(Xaml::UIElement const& receiver, Xaml::UIElement caster)
    {
        for (; caster; caster = UIElement::node(caster).visual_parent())
        {
            if (receiver == caster)
                throw hresult_invalid_argument(L"An ancestor element cannot be added to the ThemeShadow.Receivers collection.");
        }
    }

#define WINUI_XAML_SHADOWRECEIVERS
#include "xaml/Microsoft.UI.Xaml/UIElementWeakCollection/UIElementWeakCollection.cpp"
#undef WINUI_XAML_SHADOWRECEIVERS
}

namespace mux::runtime
{
    using ThemeShadow = xaml::Media::implementation::ThemeShadow;
    using Collection = xaml::implementation::UIElementWeakCollection;

    xaml::UIElementWeakCollection shadow_receivers(xaml::Media::ThemeShadow const& shadow)
    {
        return shadow ? winrt::get_self<ThemeShadow>(shadow)->receivers.get() : nullptr;
    }

    xaml::UIElementWeakCollection add_shadow_caster(xaml::Media::ThemeShadow const& shadow, Visual const& caster)
    {
        if (!shadow) return nullptr;
        auto receivers = winrt::get_self<ThemeShadow>(shadow)->Receivers();
        winrt::get_self<Collection>(receivers)->add_caster(caster);
        return receivers;
    }

    void remove_shadow_caster(xaml::UIElementWeakCollection const& receivers, Visual const& caster) noexcept
    {
        if (receivers) winrt::get_self<Collection>(receivers)->remove_caster(caster);
    }
}

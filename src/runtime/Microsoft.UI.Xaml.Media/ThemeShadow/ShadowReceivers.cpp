// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ShadowReceivers.h"
#include "ThemeShadow.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"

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

    weak_ref<UIElementWeakCollection::Element> UIElementWeakCollection::reference(Element const& item) const
    {
        if (!item) throw hresult_invalid_argument();
        for (auto const& caster : casters) check_receiver(item, caster.get());
        return make_weak(item);
    }

    void UIElementWeakCollection::add_caster(Element const& caster)
    {
        std::erase_if(casters, [](auto const& item) { return !item.get(); });
        casters.push_back(make_weak(caster));
    }

    void UIElementWeakCollection::remove_caster(Element const& caster) noexcept
    {
        std::erase_if(casters, [&](auto const& item)
        {
            auto owner = item.get();
            return !owner || owner == caster;
        });
    }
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

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    xaml::UIElementWeakCollection shadow_receivers(xaml::Media::ThemeShadow const&);
    xaml::UIElementWeakCollection add_shadow_caster(xaml::Media::ThemeShadow const&, xaml::UIElement const&);
    void remove_shadow_caster(xaml::UIElementWeakCollection const&, xaml::UIElement const&) noexcept;
}

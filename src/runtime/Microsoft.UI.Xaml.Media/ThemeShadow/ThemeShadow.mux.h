// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.ThemeShadow.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/UIElementWeakCollection/UIElementWeakCollection.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct ThemeShadow : generated::ThemeShadowT<ThemeShadow>
    {
        Xaml::UIElementWeakCollection Receivers()
        {
            if (!receivers.get()) receivers.set(make<Xaml::implementation::UIElementWeakCollection>());
            return receivers.get();
        }
        mux::runtime::tracker_ref<Xaml::UIElementWeakCollection> receivers{ tracking };
    };
}

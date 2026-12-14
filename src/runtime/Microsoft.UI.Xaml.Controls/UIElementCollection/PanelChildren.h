// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::implementation { struct UIElement; }

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::UIElementCollection panel_children(Xaml::implementation::UIElement& owner,
        mux::runtime::tracker_ref<Controls::UIElementCollection>& collection);
    mux::runtime::Visuals panel_snapshot(mux::runtime::tracker_ref<Controls::UIElementCollection> const& collection);
}

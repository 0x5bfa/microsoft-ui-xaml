// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.NavigationTransitionInfo.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct NavigationTransitionInfo : generated::NavigationTransitionInfoT<NavigationTransitionInfo>
    {
        // Phone transition descriptors without persisted settings use the state "0".
        virtual hstring GetNavigationStateCore() { return L"0"; }
        virtual void SetNavigationStateCore(hstring const&) {}
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.CommonNavigationTransitionInfo.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct CommonNavigationTransitionInfo : generated::CommonNavigationTransitionInfoT<CommonNavigationTransitionInfo>
    {
        hstring GetNavigationStateCore() override;
        void SetNavigationStateCore(hstring const& value) override;
    };
}

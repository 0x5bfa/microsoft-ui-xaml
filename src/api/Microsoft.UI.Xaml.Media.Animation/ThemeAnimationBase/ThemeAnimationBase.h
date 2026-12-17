// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ThemeAnimationBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ThemeAnimationBase : generated::ThemeAnimationBaseT<ThemeAnimationBase>
    {
        void CreateTimelinesInternal(bool, Animation::TimelineCollection const&)
        {
            // The protected base has no timeline generator. A composed subclass supplies it.
            throw hresult_not_implemented();
        }
    };
}

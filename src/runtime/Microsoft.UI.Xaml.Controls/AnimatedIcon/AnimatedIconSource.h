// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnimatedIconSource : generated::AnimatedIconSourceT<AnimatedIconSource>
    {
        Controls::IconElement CreateIconElementCore() override { return Controls::AnimatedIcon(); }
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}

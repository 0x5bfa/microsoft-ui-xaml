// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsRepeater.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeater : generated::ItemsRepeaterT<ItemsRepeater>
    {
        using Options = Controls::ElementRealizationOptions;
        Visual realize(int32_t, Options);
        void recycle(Visual const&);
    };
}

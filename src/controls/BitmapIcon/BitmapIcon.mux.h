// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.BitmapIcon.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct BitmapIcon : generated::BitmapIconT<BitmapIcon>
    {
        static bool DefaultShowAsMonochrome() { return true; }
        void prepare() override;
    };
}

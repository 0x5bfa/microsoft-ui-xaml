// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ImageIcon.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ImageIcon : generated::ImageIconT<ImageIcon>
    {
        void prepare() override;
    };
}

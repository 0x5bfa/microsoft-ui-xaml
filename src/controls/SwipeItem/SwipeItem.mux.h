// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SwipeItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SwipeItem : generated::SwipeItemT<SwipeItem>
    {
        void InvokeSwipe(Controls::SwipeControl const&);
        Controls::AppBarButton GenerateControl(Xaml::Style const&);

    private:
        void replaced(Property const&, Object const&, Object const&) override;
    };
}

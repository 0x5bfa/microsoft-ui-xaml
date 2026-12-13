// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Flyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Flyout : generated::FlyoutT<Flyout>
    {
        Controls::Control CreatePresenter() override;
        void replaced(Property const&, Object const&, Object const&) override;
    };
}

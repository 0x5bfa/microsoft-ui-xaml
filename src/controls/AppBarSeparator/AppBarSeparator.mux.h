// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AppBarSeparator.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AppBarSeparator : generated::AppBarSeparatorT<AppBarSeparator>
    {
        Object initial(Property const&) override;
        Visual default_content() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
    };
}

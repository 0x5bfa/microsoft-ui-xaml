// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.UserControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct UserControl : generated::UserControlT<UserControl>
    {
        Visual default_content() override { return Content(); }
        void replaced(Property const&, Object const&, Object const&) override;
    };
}

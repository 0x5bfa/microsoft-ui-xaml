// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RowDefinition.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RowDefinition : generated::RowDefinitionT<RowDefinition>
    {
        double ActualHeight() { return actual; }
        double actual{};
        Object initial(Property const&) override;
        std::function<void()> invalidate;
        void changed(Property const&) override { if (invalidate) invalidate(); }
    };
}

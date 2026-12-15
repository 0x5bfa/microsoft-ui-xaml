// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ColumnDefinition.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ColumnDefinition : generated::ColumnDefinitionT<ColumnDefinition>
    {
        double ActualWidth() { return actual; }
        double actual{};
        Object initial(Property const&) override;
        std::function<void()> invalidate;
        void changed(Property const&) override { if (invalidate) invalidate(); }
    };
}

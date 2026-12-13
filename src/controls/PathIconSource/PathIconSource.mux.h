// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PathIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PathIconSource : generated::PathIconSourceT<PathIconSource>
    {
        Controls::IconElement CreateIconElementCore() override
        {
            Controls::PathIcon icon;
            icon.Data(Data());
            return icon;
        }

        Identifier GetIconElementPropertyCore(Identifier const& key) override
        {
            if (key == DataProperty()) return Controls::PathIcon::DataProperty();
            return IconSource::GetIconElementPropertyCore(key);
        }
    };
}

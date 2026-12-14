// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"

namespace mux::runtime
{
    inline winrt::hstring command_string(UINT id, wchar_t const* fallback)
    {
        return localized_string(id, fallback);
    }
}

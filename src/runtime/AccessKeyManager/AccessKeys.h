// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/WinRT/Host.h"

namespace mux::runtime::access
{
    void close(xaml::XamlRoot const&);
    bool key(xaml::XamlRoot const&, Key, bool, Modifiers);
    void draw(xaml::XamlRoot const&, Surface&);
}

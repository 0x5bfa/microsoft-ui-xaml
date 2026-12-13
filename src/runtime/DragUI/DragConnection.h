// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/WinRT/Host.h"

namespace mux::runtime::drag
{
    struct Connection;
    std::shared_ptr<Connection> listen(std::weak_ptr<Host> const&, winrt::Microsoft::UI::Content::ContentIsland const&);
    void automatic(Visual, input::PointerPoint const&);
}

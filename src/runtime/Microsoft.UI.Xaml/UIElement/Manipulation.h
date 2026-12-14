// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/winrt/Host.h"

namespace mux::runtime
{
    struct ManipulationState;

    // Register the contact before a PointerPressed handler can explicitly
    // redirect or cancel it. Feed samples after the routed pointer event.
    void manipulation_pressed(Host&, PointerState&);
    bool manipulation_pointer(Host&, PointerAction, PointerState&);
    void manipulation_leaving(Visual const&);
    bool is_scroll_port(Visual const&);
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/WinRT/Host.h"

namespace mux::runtime::popups
{
    // Render above root content and below flyout presenters.
    void draw(Host&, Size);
    void close(Host&);

    // Pass the root hit in target. A true return consumes the pointer event.
    bool pointer(Host&, PointerAction, Point, Visual& target);
    Visual scope(Host&);
    bool allows_focus(Host&, Visual const&);
    bool key(Host&, Key, Modifiers);
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    winrt::com_ptr<ID2D1DeviceContext> drawing_context(Surface&);
}

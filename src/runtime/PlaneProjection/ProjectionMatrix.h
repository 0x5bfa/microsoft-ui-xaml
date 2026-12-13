// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    winrt::Windows::Foundation::Numerics::float4x4 element_matrix(xaml::UIElement const&, float width, float height);
}

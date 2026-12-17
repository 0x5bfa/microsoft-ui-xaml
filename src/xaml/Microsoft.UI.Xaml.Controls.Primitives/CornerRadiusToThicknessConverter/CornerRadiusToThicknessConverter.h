// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CornerRadiusToThicknessConverter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CornerRadiusToThicknessConverter : generated::CornerRadiusToThicknessConverterT<CornerRadiusToThicknessConverter>
    {
        using TypeName = mux::runtime::TypeName;
        Object Convert(Object const& value, TypeName const&, Object const&, hstring const&);
        Object ConvertBack(Object const&, TypeName const&, Object const&, hstring const&);
    };
}

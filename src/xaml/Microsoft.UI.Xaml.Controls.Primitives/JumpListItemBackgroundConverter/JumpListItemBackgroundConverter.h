// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.JumpListItemBackgroundConverter.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/JumpListItemBackgroundConverter/JumpBrush.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct JumpListItemBackgroundConverter : generated::JumpListItemBackgroundConverterT<JumpListItemBackgroundConverter>
    {
        static Media::Brush DefaultEnabled();
        static Media::Brush DefaultDisabled();
        using TypeName = winrt::Windows::UI::Xaml::Interop::TypeName;
        Object Convert(Object const& value, TypeName const&, Object const&, hstring const&);
        Object ConvertBack(Object const&, TypeName const&, Object const&, hstring const&);
    };
}

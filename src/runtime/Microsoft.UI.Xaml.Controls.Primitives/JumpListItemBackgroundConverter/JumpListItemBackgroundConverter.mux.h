// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.JumpListItemBackgroundConverter.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/JumpListItemBackgroundConverter/JumpBrush.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct JumpListItemBackgroundConverter : generated::JumpListItemBackgroundConverterT<JumpListItemBackgroundConverter>
    {
        static Media::Brush DefaultEnabled() { return jump_brush(L"JumpListDefaultEnabledBackground"); }
        static Media::Brush DefaultDisabled() { return jump_brush(L"JumpListDefaultDisabledBackground"); }
        using TypeName = winrt::Windows::UI::Xaml::Interop::TypeName;
        Object Convert(Object const& value, TypeName const&, Object const&, hstring const&)
        {
            auto group = value.try_as<Data::ICollectionViewGroup>();
            return group && group.GroupItems().Size() ? Enabled() : Disabled();
        }
        Object ConvertBack(Object const&, TypeName const&, Object const&, hstring const&)
        {
            throw hresult_not_implemented();
        }
    };
}

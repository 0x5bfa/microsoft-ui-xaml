// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.JumpListItemBackgroundConverter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    Media::Brush JumpListItemBackgroundConverter::DefaultEnabled() { return jump_brush(L"JumpListDefaultEnabledBackground"); }

    Media::Brush JumpListItemBackgroundConverter::DefaultDisabled() { return jump_brush(L"JumpListDefaultDisabledBackground"); }

    JumpListItemBackgroundConverter::Object JumpListItemBackgroundConverter::Convert(Object const& value, TypeName const&, Object const&, hstring const&)
    {
            auto group = value.try_as<Data::ICollectionViewGroup>();
            return group && group.GroupItems().Size() ? Enabled() : Disabled();
        }

    JumpListItemBackgroundConverter::Object JumpListItemBackgroundConverter::ConvertBack(Object const&, TypeName const&, Object const&, hstring const&)
    {
            throw hresult_not_implemented();
        }
}

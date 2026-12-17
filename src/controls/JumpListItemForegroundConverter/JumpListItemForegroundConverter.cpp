// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.JumpListItemForegroundConverter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    Media::Brush JumpListItemForegroundConverter::DefaultEnabled() { return jump_brush(L"JumpListDefaultEnabledForeground"); }

    Media::Brush JumpListItemForegroundConverter::DefaultDisabled() { return jump_brush(L"JumpListDefaultDisabledForeground"); }

    JumpListItemForegroundConverter::Object JumpListItemForegroundConverter::Convert(Object const& value, TypeName const&, Object const&, hstring const&)
    {
            auto group = value.try_as<Data::ICollectionViewGroup>();
            return group && group.GroupItems().Size() ? Enabled() : Disabled();
        }

    JumpListItemForegroundConverter::Object JumpListItemForegroundConverter::ConvertBack(Object const&, TypeName const&, Object const&, hstring const&)
    {
            throw hresult_not_implemented();
        }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Markup.ProvideValueTargetProperty.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    ProvideValueTargetProperty::ProvideValueTargetProperty(Markup::IXamlMember const& member)
    {
            if (!member) throw hresult_invalid_argument();
            name = member.Name();
            if (auto valueType = member.Type()) type = valueType.UnderlyingType();
            if (auto owner = member.TargetType()) declaringType = owner.UnderlyingType();
        }

    hstring ProvideValueTargetProperty::Name() const { return name; }

    ProvideValueTargetProperty::TypeName ProvideValueTargetProperty::Type() const { return type; }

    ProvideValueTargetProperty::TypeName ProvideValueTargetProperty::DeclaringType() const { return declaringType; }
}

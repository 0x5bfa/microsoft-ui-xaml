// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Markup.ProvideValueTargetProperty.g.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    struct ProvideValueTargetProperty : ProvideValueTargetPropertyT<ProvideValueTargetProperty>
    {
        using TypeName = mux::runtime::TypeName;

        ProvideValueTargetProperty() = default;
        explicit ProvideValueTargetProperty(Markup::IXamlMember const& member)
        {
            if (!member) throw hresult_invalid_argument();
            name = member.Name();
            if (auto valueType = member.Type()) type = valueType.UnderlyingType();
            if (auto owner = member.TargetType()) declaringType = owner.UnderlyingType();
        }

        hstring Name() const { return name; }
        TypeName Type() const { return type; }
        TypeName DeclaringType() const { return declaringType; }

    private:
        hstring name;
        TypeName type{}, declaringType{};
    };
}

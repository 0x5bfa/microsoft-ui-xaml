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
        explicit ProvideValueTargetProperty(Markup::IXamlMember const& member);

        hstring Name() const;
        TypeName Type() const;
        TypeName DeclaringType() const;

    private:
        hstring name;
        TypeName type{}, declaringType{};
    };
}

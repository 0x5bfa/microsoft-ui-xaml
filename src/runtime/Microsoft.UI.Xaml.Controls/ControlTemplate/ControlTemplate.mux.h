// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/FrameworkTemplate/FrameworkTemplate.mux.h"

#include "Controls.ControlTemplate.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ControlTemplate : ControlTemplateT<ControlTemplate, Xaml::implementation::FrameworkTemplate>
    {
        using TypeName = mux::runtime::TypeName;
        TypeName TargetType() { return target; }
        void TargetType(TypeName const& value) { target = value; }
        static void bind(Controls::Control const&, Identifier const& source, Xaml::DependencyPropertyChangedCallback const&);
        static void bind(Controls::Control const&, Identifier const& source, Xaml::FrameworkElement const&, Identifier const& target);
        TypeName target{};
        int32_t connectionId{ -1 };
        std::function<Xaml::UIElement(Controls::Control const&)> build;
    };
}

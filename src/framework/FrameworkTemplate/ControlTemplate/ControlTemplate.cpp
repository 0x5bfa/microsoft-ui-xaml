// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERACTION)
    void ControlTemplate::bind(Controls::Control const& parent, Identifier const& source,
        Xaml::DependencyPropertyChangedCallback const& apply)
    {
        apply(parent, source);
        auto& tokens = get_self<Control>(parent)->templateTokens;
        auto token = parent.RegisterPropertyChangedCallback(source, apply);
        try { tokens.emplace_back(source, token); }
        catch (...) { parent.UnregisterPropertyChangedCallback(source, token); throw; }
    }

    void ControlTemplate::bind(Controls::Control const& parent, Identifier const& source,
        Xaml::FrameworkElement const& target, Identifier const& dp)
    {
        get_self<Control>(parent)->template_binding(target, dp, source);
    }
#else
#include "Controls.ControlTemplate.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ControlTemplate::TypeName ControlTemplate::TargetType() { return target; }

    void ControlTemplate::TargetType(TypeName const& value) { target = value; }
}
#endif

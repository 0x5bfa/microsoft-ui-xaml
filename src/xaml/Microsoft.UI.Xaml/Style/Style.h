// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "xaml/Microsoft.UI.Xaml/SetterBase/SetterBase.h"
#include "xaml/Microsoft.UI.Xaml/SetterBaseCollection/SetterBaseCollection.h"

#include "Style.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Style : StyleT<Style, DependencyObject>
    {
        using TypeName = mux::runtime::TypeName;
        Style() = default;
        explicit Style(TypeName const& value);
        bool IsSealed();
        void check();
        TypeName TargetType();
        void TargetType(TypeName const& value);
        Xaml::Style BasedOn();
        void BasedOn(Xaml::Style const& value);
        Xaml::SetterBaseCollection Setters();
        void Seal();
        bool sealed{}, sealing{};
        TypeName type{};
        mux::runtime::tracker_ref<Xaml::Style> parent{ tracking };
        mux::runtime::tracker_ref<Xaml::SetterBaseCollection> setters{ tracking };
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

#include "SetterBase.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SetterBase : SetterBaseT<SetterBase, DependencyObject>
    {
        bool IsSealed() { return sealed; }
        void check() { if (sealed) throw hresult_illegal_method_call(); }
        bool sealed{};
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"

#include "SetterBase.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SetterBase : SetterBaseT<SetterBase, DependencyObject>
    {
        bool IsSealed();
        void check();
        bool sealed{};
    };
}

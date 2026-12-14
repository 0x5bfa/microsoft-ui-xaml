// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InputScope.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InputScope : generated::InputScopeT<InputScope>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<Input::InputScopeName>;
        List Names()
        {
            if (!names.get()) names.set(make<mux::runtime::ObjectVector<Input::InputScopeName>>());
            return names.get();
        }
        mux::runtime::tracker_ref<List> names{ tracking };
    };
}

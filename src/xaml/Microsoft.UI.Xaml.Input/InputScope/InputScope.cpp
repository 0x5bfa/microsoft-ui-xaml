// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.InputScope.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    InputScope::List InputScope::Names()
    {
            if (!names.get()) names.set(make<mux::runtime::ObjectVector<Input::InputScopeName>>());
            return names.get();
        }
}

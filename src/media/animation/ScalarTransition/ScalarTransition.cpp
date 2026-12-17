// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ScalarTransition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    ScalarTransition::DurationType ScalarTransition::Duration() { return duration; }

    void ScalarTransition::Duration(DurationType value)
    {
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }
}

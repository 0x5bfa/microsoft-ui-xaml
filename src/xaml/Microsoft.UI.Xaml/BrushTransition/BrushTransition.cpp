// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "BrushTransition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    BrushTransition::DurationType BrushTransition::Duration() { return duration; }

    void BrushTransition::Duration(DurationType value)
    {
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }
}

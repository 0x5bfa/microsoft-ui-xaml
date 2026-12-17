// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.SnapPointBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void SnapPointBase::validate(double offset, double interval, double start, double end)
    {
            if (end <= start) throw hresult_invalid_argument(L"'end' must be greater than 'start'.");
            if (offset < start || offset > end) throw hresult_invalid_argument(L"'offset' must be within [start, end].");
            if (interval <= 0) throw hresult_invalid_argument(L"'interval' must be strictly positive.");
        }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "SetterBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool SetterBase::IsSealed() { return sealed; }

    void SetterBase::check() { if (sealed) throw hresult_illegal_method_call(); }
}

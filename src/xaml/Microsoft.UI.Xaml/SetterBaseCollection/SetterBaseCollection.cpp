// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "SetterBaseCollection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool SetterBaseCollection::IsSealed() { return !!validate; }
}

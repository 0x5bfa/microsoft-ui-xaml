// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.MapControlMapServiceErrorOccurredEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    MapControlMapServiceErrorOccurredEventArgs::MapControlMapServiceErrorOccurredEventArgs(hstring const& value) : diagnostic(value) {}

    hstring MapControlMapServiceErrorOccurredEventArgs::DiagnosticMessage() const { return diagnostic; }
}

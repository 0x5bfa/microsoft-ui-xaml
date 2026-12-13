// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MapControlMapServiceErrorOccurredEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MapControlMapServiceErrorOccurredEventArgs :
        MapControlMapServiceErrorOccurredEventArgsT<MapControlMapServiceErrorOccurredEventArgs>
    {
        explicit MapControlMapServiceErrorOccurredEventArgs(hstring const& value) : diagnostic(value) {}
        hstring DiagnosticMessage() const { return diagnostic; }

    private:
        hstring diagnostic;
    };
}

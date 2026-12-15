// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.HyperlinkClickEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct HyperlinkClickEventArgs : HyperlinkClickEventArgsT<HyperlinkClickEventArgs, Xaml::implementation::RoutedEventArgs>
    {
    };
}

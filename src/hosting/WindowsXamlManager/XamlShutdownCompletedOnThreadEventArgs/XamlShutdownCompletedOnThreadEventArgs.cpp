// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Hosting.XamlShutdownCompletedOnThreadEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    XamlShutdownCompletedOnThreadEventArgs::XamlShutdownCompletedOnThreadEventArgs(Shutdown const& value) : args(value) {}

    winrt::Windows::Foundation::Deferral XamlShutdownCompletedOnThreadEventArgs::GetDispatcherQueueDeferral() { return args.GetDeferral(); }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.XamlShutdownCompletedOnThreadEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct XamlShutdownCompletedOnThreadEventArgs : XamlShutdownCompletedOnThreadEventArgsT<XamlShutdownCompletedOnThreadEventArgs>
    {
        using Shutdown = UI::Dispatching::DispatcherQueueShutdownStartingEventArgs;
        explicit XamlShutdownCompletedOnThreadEventArgs(Shutdown const& value) : args(value) {}
        winrt::Windows::Foundation::Deferral GetDispatcherQueueDeferral() { return args.GetDeferral(); }
        Shutdown args;
    };
}

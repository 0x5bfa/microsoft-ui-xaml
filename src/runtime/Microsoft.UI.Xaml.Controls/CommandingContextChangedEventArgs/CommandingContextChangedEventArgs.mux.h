// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CommandingContextChangedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandContext.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CommandingContextChangedEventArgs : mux::runtime::CommandEventArgs<CommandingContextChangedEventArgs,
        CommandingContextChangedEventArgsT<CommandingContextChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using CommandEventArgs::CommandEventArgs;
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContentDialogClosedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialogClosedEventArgs : ContentDialogClosedEventArgsT<ContentDialogClosedEventArgs>
    {
        explicit ContentDialogClosedEventArgs(ContentDialogResult value) : result(value) {}
        ContentDialogResult Result() const { return result; }

    private:
        ContentDialogResult const result;
    };
}

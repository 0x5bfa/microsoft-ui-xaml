// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogClosingDeferral.h"
#include "Controls.ContentDialogClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialogClosingEventArgs : ContentDialogClosingEventArgsT<ContentDialogClosingEventArgs>
    {
        ContentDialogClosingEventArgs(ContentDialogResult result, std::function<void(bool)> callback);

        ContentDialogResult Result() const;
        bool Cancel() const;
        void Cancel(bool value);
        Controls::ContentDialogClosingDeferral GetDeferral();
        void finish_dispatch();

    private:
        ContentDialogResult const result;
        std::shared_ptr<DialogEventState> state;
    };
}

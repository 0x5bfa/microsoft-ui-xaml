// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialogButtonClickDeferral.h"
#include "Controls.ContentDialogButtonClickEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialogButtonClickEventArgs : ContentDialogButtonClickEventArgsT<ContentDialogButtonClickEventArgs>
    {
        explicit ContentDialogButtonClickEventArgs(std::function<void(bool)> callback);

        bool Cancel() const;
        void Cancel(bool value);
        Controls::ContentDialogButtonClickDeferral GetDeferral();
        void finish_dispatch();

    private:
        std::shared_ptr<DialogEventState> state;
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialogButtonClickDeferral/ContentDialogButtonClickDeferral.mux.h"
#include "Controls.ContentDialogButtonClickEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialogButtonClickEventArgs : ContentDialogButtonClickEventArgsT<ContentDialogButtonClickEventArgs>
    {
        explicit ContentDialogButtonClickEventArgs(std::function<void(bool)> callback)
            : state(std::make_shared<DialogEventState>(std::move(callback))) {}

        bool Cancel() const { return state->cancel; }
        void Cancel(bool value) { state->cancel = value; }
        Controls::ContentDialogButtonClickDeferral GetDeferral()
        {
            return DialogEventState::defer<ContentDialogButtonClickDeferral>(state);
        }
        void finish_dispatch() { state->finish_dispatch(); }

    private:
        std::shared_ptr<DialogEventState> state;
    };
}

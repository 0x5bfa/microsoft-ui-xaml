// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialogClosingDeferral/ContentDialogClosingDeferral.mux.h"
#include "Controls.ContentDialogClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialogClosingEventArgs : ContentDialogClosingEventArgsT<ContentDialogClosingEventArgs>
    {
        ContentDialogClosingEventArgs(ContentDialogResult result, std::function<void(bool)> callback)
            : result(result), state(std::make_shared<DialogEventState>(std::move(callback))) {}

        ContentDialogResult Result() const { return result; }
        bool Cancel() const { return state->cancel; }
        void Cancel(bool value) { state->cancel = value; }
        Controls::ContentDialogClosingDeferral GetDeferral()
        {
            return DialogEventState::defer<ContentDialogClosingDeferral>(state);
        }
        void finish_dispatch() { state->finish_dispatch(); }

    private:
        ContentDialogResult const result;
        std::shared_ptr<DialogEventState> state;
    };
}

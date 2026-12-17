// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ContentDialogClosingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContentDialogClosingEventArgs::ContentDialogClosingEventArgs(ContentDialogResult result, std::function<void(bool)> callback) : result(result), state(std::make_shared<DialogEventState>(std::move(callback))) {}

    ContentDialogResult ContentDialogClosingEventArgs::Result() const { return result; }

    bool ContentDialogClosingEventArgs::Cancel() const { return state->cancel; }

    void ContentDialogClosingEventArgs::Cancel(bool value) { state->cancel = value; }

    Controls::ContentDialogClosingDeferral ContentDialogClosingEventArgs::GetDeferral()
    {
            return DialogEventState::defer<ContentDialogClosingDeferral>(state);
        }

    void ContentDialogClosingEventArgs::finish_dispatch() { state->finish_dispatch(); }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ContentDialogButtonClickEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContentDialogButtonClickEventArgs::ContentDialogButtonClickEventArgs(std::function<void(bool)> callback) : state(std::make_shared<DialogEventState>(std::move(callback))) {}

    bool ContentDialogButtonClickEventArgs::Cancel() const { return state->cancel; }

    void ContentDialogButtonClickEventArgs::Cancel(bool value) { state->cancel = value; }

    Controls::ContentDialogButtonClickDeferral ContentDialogButtonClickEventArgs::GetDeferral()
    {
            return DialogEventState::defer<ContentDialogButtonClickDeferral>(state);
        }

    void ContentDialogButtonClickEventArgs::finish_dispatch() { state->finish_dispatch(); }
}

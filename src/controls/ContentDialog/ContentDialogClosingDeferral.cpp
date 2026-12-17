// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ContentDialogClosingDeferral.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContentDialogClosingDeferral::ContentDialogClosingDeferral(std::shared_ptr<DialogEventState> const& state) : deferral(state) {}

    void ContentDialogClosingDeferral::Complete() { deferral.complete(); }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ContentDialogButtonClickDeferral.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ContentDialogButtonClickDeferral::ContentDialogButtonClickDeferral(std::shared_ptr<DialogEventState> const& state) : deferral(state) {}

    void ContentDialogButtonClickDeferral::Complete() { deferral.complete(); }
}

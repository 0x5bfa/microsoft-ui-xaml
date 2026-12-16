// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/DialogDeferral.h"
#include "Controls.ContentDialogButtonClickDeferral.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContentDialogButtonClickDeferral : ContentDialogButtonClickDeferralT<ContentDialogButtonClickDeferral>
    {
        explicit ContentDialogButtonClickDeferral(std::shared_ptr<DialogEventState> const& state) : deferral(state) {}
        void Complete() { deferral.complete(); }

    private:
        DialogDeferral deferral;
    };
}

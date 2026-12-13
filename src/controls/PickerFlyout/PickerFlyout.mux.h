// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PickerFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PickerFlyout : generated::PickerFlyoutT<PickerFlyout>
    {
        winrt::Windows::Foundation::IAsyncOperation<bool> ShowAtAsync(Xaml::FrameworkElement const& target)
        {
            return show<bool>(target);
        }
        bool ShouldShowConfirmationButtons() override { return ConfirmationButtonsVisible(); }
        Controls::Control CreatePresenter() override { return present(Content(), ShouldShowConfirmationButtons()); }
        void OnConfirmed() override;
    };
}

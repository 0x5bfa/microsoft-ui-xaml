// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PICKERFLYOUTBASE)
    void PickerFlyout::OnConfirmed()
    {
        complete(box_value(true));
        using Args = Controls::PickerConfirmedEventArgs;
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::PickerFlyout, Args>>(
            L"Microsoft.UI.Xaml.Controls.PickerFlyout.Confirmed", get_strong().as<Controls::PickerFlyout>(), Args{});
        Hide();
    }
#else
#include "Controls.PickerFlyout.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::Windows::Foundation::IAsyncOperation<bool> PickerFlyout::ShowAtAsync(Xaml::FrameworkElement const& target)
    {
            return show<bool>(target);
        }

    bool PickerFlyout::ShouldShowConfirmationButtons() { return ConfirmationButtonsVisible(); }

    Controls::Control PickerFlyout::CreatePresenter() { return present(Content(), ShouldShowConfirmationButtons()); }
}
#endif

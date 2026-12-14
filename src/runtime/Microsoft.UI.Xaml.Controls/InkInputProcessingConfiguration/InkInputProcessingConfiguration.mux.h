// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkInputProcessingConfiguration.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Manipulable subset of Windows.UI.Input.Inking.InkInputProcessingConfiguration. The mode
    // is cached on the UI thread and marshaled to the ink thread on set.
    struct InkInputProcessingConfiguration : InkInputProcessingConfigurationT<InkInputProcessingConfiguration>
    {
        InkInputProcessingConfiguration(muxc::InkPresenter const& owner);

        muxc::InkInputProcessingMode Mode() const noexcept;
        void Mode(muxc::InkInputProcessingMode const& value);

        muxc::InkInputRightDragAction RightDragAction() const noexcept;
        void RightDragAction(muxc::InkInputRightDragAction const& value);

    private:
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };
        muxc::InkInputProcessingMode m_mode{ muxc::InkInputProcessingMode::Inking };
        muxc::InkInputRightDragAction m_rightDragAction{ muxc::InkInputRightDragAction::LeaveUnprocessed };
    };
}

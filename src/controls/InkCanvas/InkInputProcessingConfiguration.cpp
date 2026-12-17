// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INKPRESENTER)
    InkInputProcessingConfiguration::InkInputProcessingConfiguration(muxc::InkPresenter const& owner)
    {
        m_owner = owner;
    }

    muxc::InkInputProcessingMode InkInputProcessingConfiguration::Mode() const noexcept
    {
        return m_mode;
    }

    void InkInputProcessingConfiguration::Mode(muxc::InkInputProcessingMode const& value)
    {
        m_mode = value;

        // Map the MUXC mirror enum to the OS enum (identical values) for the ink thread.
        auto osMode = static_cast<inking::InkInputProcessingMode>(static_cast<int32_t>(value));
        RunOnInkHostThread(m_owner,
            [osMode](inking::InkPresenter const& presenter)
            {
                presenter.InputProcessingConfiguration().Mode(osMode);
            });
    }

    muxc::InkInputRightDragAction InkInputProcessingConfiguration::RightDragAction() const noexcept
    {
        return m_rightDragAction;
    }

    void InkInputProcessingConfiguration::RightDragAction(muxc::InkInputRightDragAction const& value)
    {
        m_rightDragAction = value;

        // Map the MUXC mirror enum to the OS enum (identical values) for the ink thread.
        auto osAction = static_cast<inking::InkInputRightDragAction>(static_cast<int32_t>(value));
        RunOnInkHostThread(m_owner,
            [osAction](inking::InkPresenter const& presenter)
            {
                presenter.InputProcessingConfiguration().RightDragAction(osAction);
            });
    }
#else
#include "Controls.InkInputProcessingConfiguration.factory.g.inl"
#endif

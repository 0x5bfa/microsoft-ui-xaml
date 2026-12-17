// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INKPRESENTER)
    InkInputConfiguration::InkInputConfiguration(muxc::InkPresenter const& owner)
    {
        m_owner = owner;
    }

    bool InkInputConfiguration::IsPrimaryBarrelButtonInputEnabled() const noexcept
    {
        return m_isPrimaryBarrelButtonInputEnabled;
    }

    void InkInputConfiguration::IsPrimaryBarrelButtonInputEnabled(bool value)
    {
        m_isPrimaryBarrelButtonInputEnabled = value;

        RunOnInkHostThread(m_owner,
            [value](inking::InkPresenter const& presenter)
            {
                presenter.InputConfiguration().IsPrimaryBarrelButtonInputEnabled(value);
            });
    }

    bool InkInputConfiguration::IsEraserInputEnabled() const noexcept
    {
        return m_isEraserInputEnabled;
    }

    void InkInputConfiguration::IsEraserInputEnabled(bool value)
    {
        m_isEraserInputEnabled = value;

        RunOnInkHostThread(m_owner,
            [value](inking::InkPresenter const& presenter)
            {
                presenter.InputConfiguration().IsEraserInputEnabled(value);
            });
    }
#else
#include "Controls.InkInputConfiguration.factory.g.inl"
#endif

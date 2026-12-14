// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkPresenter/InkInput.h"
#include "Controls.InkInputConfiguration.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Manipulable subset of Windows.UI.Input.Inking.InkInputConfiguration. The flags are cached
    // on the UI thread and marshaled to the ink thread on set.
    struct InkInputConfiguration : InkInputConfigurationT<InkInputConfiguration>
    {
        InkInputConfiguration(muxc::InkPresenter const& owner);

        bool IsPrimaryBarrelButtonInputEnabled() const noexcept;
        void IsPrimaryBarrelButtonInputEnabled(bool value);

        bool IsEraserInputEnabled() const noexcept;
        void IsEraserInputEnabled(bool value);

    private:
        winrt::weak_ref<muxc::InkPresenter> m_owner{ nullptr };
        bool m_isPrimaryBarrelButtonInputEnabled{ true };
        bool m_isEraserInputEnabled{ true };
    };
}

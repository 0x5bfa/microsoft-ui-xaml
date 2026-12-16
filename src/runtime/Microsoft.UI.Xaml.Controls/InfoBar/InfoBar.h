// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InfoBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InfoBar : generated::InfoBarT<InfoBar>
    {
        InfoBar();
        static bool DefaultIsClosable() { return true; }
        static bool DefaultIsIconVisible() { return true; }
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void OnCloseButtonClick();
        void OnIsOpenChanged();
        void UpdateVisibility(bool notify = true, bool force = false);
        void UpdateSeverity();
        void UpdateIcon();
        void UpdateIconVisibility();
        void UpdateCloseButton();
        void UpdateForeground();
        void UpdateContentPosition();

        InfoBarCloseReason m_lastCloseReason{ InfoBarCloseReason::Programmatic };
        Controls::Button::Click_revoker m_closeButtonClickRevoker{};
        bool m_templateApplied{};
        bool m_notifyOpen{};
        bool m_isVisible{};
        bool m_defaultContent{};
    };
}

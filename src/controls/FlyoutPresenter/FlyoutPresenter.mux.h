// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FlyoutPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FlyoutPresenter : generated::FlyoutPresenterT<FlyoutPresenter>
    {
        static bool DefaultIsDefaultShadowEnabled() { return true; }

        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::FlyoutPresenterAutomationPeer(self().as<Controls::FlyoutPresenter>());
        }

        void OnApplyTemplate() override
        {
            ContentControl::OnApplyTemplate();
            if (auto child = visual.get(); child && IsDefaultShadowEnabled() && !child.Shadow())
            {
                child.Shadow(Media::ThemeShadow{});
                auto translation = child.Translation();
                translation.z = 32.f;
                child.Translation(translation);
            }
        }
    };
}

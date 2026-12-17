// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.FlyoutPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool FlyoutPresenter::DefaultIsDefaultShadowEnabled() { return true; }

    FlyoutPresenter::Peer FlyoutPresenter::OnCreateAutomationPeer()
    {
            return Automation::Peers::FlyoutPresenterAutomationPeer(self().as<Controls::FlyoutPresenter>());
        }

    void FlyoutPresenter::OnApplyTemplate()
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
}

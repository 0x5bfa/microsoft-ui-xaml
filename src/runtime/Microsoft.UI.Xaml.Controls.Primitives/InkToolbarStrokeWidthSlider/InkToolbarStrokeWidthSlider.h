// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.Primitives.InkToolbarStrokeWidthSlider.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct InkToolbarStrokeWidthSlider : generated::InkToolbarStrokeWidthSliderT<InkToolbarStrokeWidthSlider>
    {
        InkToolbarStrokeWidthSlider();

        // IUIElement overrides
        Automation::Peers::AutomationPeer OnCreateAutomationPeer() override;

    private:
        void OnValueChangedEvent(winrt::Windows::Foundation::IInspectable const& sender, Controls::Primitives::RangeBaseValueChangedEventArgs const& args);
    };
}

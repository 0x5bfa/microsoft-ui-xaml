// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Navigation.FrameNavigationOptions.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    bool FrameNavigationOptions::IsNavigationStackEnabled() { tracking.check_thread(); return enabled; }

    void FrameNavigationOptions::IsNavigationStackEnabled(bool value) { tracking.check_thread(); enabled = value; }

    FrameNavigationOptions::Transition FrameNavigationOptions::TransitionInfoOverride() { tracking.check_thread(); return transition.get(); }

    void FrameNavigationOptions::TransitionInfoOverride(Transition const& value) { tracking.check_thread(); transition.set(value); }
}

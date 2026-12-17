// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.NavigationTransitionInfo.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    hstring NavigationTransitionInfo::GetNavigationStateCore() { return L"0"; }

    void NavigationTransitionInfo::SetNavigationStateCore(hstring const&) {}
}

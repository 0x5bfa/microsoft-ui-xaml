// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.CommonNavigationTransitionInfo.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    hstring CommonNavigationTransitionInfo::GetNavigationStateCore() { return IsStaggeringEnabled() ? L"1" : L"0"; }

    void CommonNavigationTransitionInfo::SetNavigationStateCore(hstring const& value) { IsStaggeringEnabled(value == L"1"); }
}

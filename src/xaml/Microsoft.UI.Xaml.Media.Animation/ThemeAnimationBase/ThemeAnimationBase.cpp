// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.ThemeAnimationBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    void ThemeAnimationBase::CreateTimelinesInternal(bool, Animation::TimelineCollection const&)
    {
            // The protected base has no timeline generator. A composed subclass supplies it.
            throw hresult_not_implemented();
        }
}

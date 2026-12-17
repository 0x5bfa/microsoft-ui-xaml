// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.KeyTimeHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Animation::KeyTime KeyTimeHelper::FromTimeSpan(winrt::Windows::Foundation::TimeSpan const& value)
    {
            if (value.count() < 0) throw hresult_invalid_argument();
            return { value };
        }
}

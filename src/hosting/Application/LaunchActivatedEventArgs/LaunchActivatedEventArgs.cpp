// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "LaunchActivatedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    hstring LaunchActivatedEventArgs::Arguments() { return {}; }

    winrt::Windows::ApplicationModel::Activation::LaunchActivatedEventArgs LaunchActivatedEventArgs::UWPLaunchActivatedEventArgs() { return nullptr; }
}

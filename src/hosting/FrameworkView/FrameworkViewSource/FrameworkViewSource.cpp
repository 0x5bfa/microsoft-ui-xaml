// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "FrameworkViewSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    FrameworkViewSource::FrameworkViewSource(Xaml::ApplicationInitializationCallback const& callback) : application(std::make_shared<ViewApplication>(callback)) {}

    winrt::Windows::ApplicationModel::Core::IFrameworkView FrameworkViewSource::CreateView()
    {
            return make<FrameworkView>(application).as<winrt::Windows::ApplicationModel::Core::IFrameworkView>();
        }
}

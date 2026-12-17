// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ContextRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    bool ContextRequestedEventArgs::TryGetPosition(Xaml::UIElement const& relativeTo, winrt::Windows::Foundation::Point& result)
    {
            result = positioned ? GetPosition(relativeTo) : winrt::Windows::Foundation::Point{};
            return positioned;
        }
}

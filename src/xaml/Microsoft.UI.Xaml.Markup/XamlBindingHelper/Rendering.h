// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::implementation { struct UIElement; }

namespace mux::runtime::markup
{
    bool rendering_suspended(xaml::implementation::UIElement& element);
    void suspend_rendering(xaml::UIElement const& target, bool suspend);
}

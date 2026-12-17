// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InkToolbarCustomToggleButton.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkToolbarCustomToggleButton::InkToolbarCustomToggleButton()
    {
            SetToggleKind(Controls::InkToolbarToggle::Custom);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarCustomToggleButton>())));
        }
}

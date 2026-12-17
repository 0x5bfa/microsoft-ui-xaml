// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERACTION)
    void UserControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ContentDescriptor) template_child(Content());
    }
#else
#include "Controls.UserControl.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    UserControl::Visual UserControl::default_content() { return Content(); }
}
#endif

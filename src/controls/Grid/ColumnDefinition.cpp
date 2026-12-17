// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LAYOUTCONTROLS)
    Object ColumnDefinition::initial(Property const& key)
    {
        if (&key == &WidthDescriptor) return box_value(GridLength{ 1, GridUnitType::Star });
        if (&key == &MaxWidthDescriptor) return box_value(double(INFINITY));
        return DependencyObject::initial(key);
    }
#else
#include "Controls.ColumnDefinition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    double ColumnDefinition::ActualWidth() { return actual; }

    void ColumnDefinition::changed(Property const&) { if (invalidate) invalidate(); }
}
#endif

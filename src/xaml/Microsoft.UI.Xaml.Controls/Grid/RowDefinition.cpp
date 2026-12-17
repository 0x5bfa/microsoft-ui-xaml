// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LAYOUTCONTROLS)
    Object RowDefinition::initial(Property const& key)
    {
        if (&key == &HeightDescriptor) return box_value(GridLength{ 1, GridUnitType::Star });
        if (&key == &MaxHeightDescriptor) return box_value(double(INFINITY));
        return DependencyObject::initial(key);
    }
#else
#include "Controls.RowDefinition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    double RowDefinition::ActualHeight() { return actual; }

    void RowDefinition::changed(Property const&) { if (invalidate) invalidate(); }
}
#endif

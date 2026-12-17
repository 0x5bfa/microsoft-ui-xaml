// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SCROLLVIEWER)
    void RangeBase::replaced(Property const& key, Object const& old, Object const& value)
    {
        Control::replaced(key, old, value);
        if (&key == &MinimumDescriptor) overridable().OnMinimumChanged(unbox_value<double>(old), Minimum());
        if (&key == &MaximumDescriptor) overridable().OnMaximumChanged(unbox_value<double>(old), Maximum());
        if (&key == &ValueDescriptor)
        {
            auto from = unbox_value<double>(old), to = unbox_value<double>(value);
            overridable().OnValueChanged(from, to);
            auto args = make_self<RangeBaseValueChangedEventArgs>(from, to);
            args->original.set(self());
            raise<Primitives::RangeBaseValueChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.RangeBase.ValueChanged",
                self().as<Primitives::RangeBase>(), args.as<Primitives::RangeBaseValueChangedEventArgs>());
        }
    }
#else
#include "Controls.Primitives.RangeBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    double RangeBase::DefaultMaximum() { return 1.; }

    double RangeBase::DefaultSmallChange() { return .1; }

    double RangeBase::DefaultLargeChange() { return 1.; }

    void RangeBase::OnMinimumChanged(double, double) {}

    void RangeBase::OnMaximumChanged(double, double) {}

    void RangeBase::OnValueChanged(double, double) {}
}
#endif

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_POINTERINPUT)
    UI::Input::PointerPoint PointerRoutedEventArgs::GetCurrentPoint(Xaml::UIElement const& element)
    {
        return mux::runtime::relative(samples.front(), element);
    }

    winrt::Windows::Foundation::Collections::IVector<UI::Input::PointerPoint>
        PointerRoutedEventArgs::GetIntermediatePoints(Xaml::UIElement const& element)
    {
        auto result = single_threaded_vector<UI::Input::PointerPoint>();
        for (auto const& sample : samples) result.Append(mux::runtime::relative(sample, element));
        return result;
    }
#else
#include "Input.PointerRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    Input::Pointer PointerRoutedEventArgs::Pointer() { return pointer; }

    mux::runtime::Modifiers PointerRoutedEventArgs::KeyModifiers() { return modifiers; }

    bool PointerRoutedEventArgs::Handled() { return handled; }

    void PointerRoutedEventArgs::Handled(bool value) { handled = value; }

    bool PointerRoutedEventArgs::IsGenerated() { return false; }
}
#endif

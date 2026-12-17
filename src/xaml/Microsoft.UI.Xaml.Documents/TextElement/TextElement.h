// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.TextElement.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct TextElement : generated::TextElementT<TextElement>
    {
        using Pointer = Documents::TextPointer;
        using Target = Xaml::DependencyObject;
        hstring Name();
        Object FindName(hstring const& key);
        Xaml::XamlRoot XamlRoot();
        void XamlRoot(Xaml::XamlRoot const& value);
        Pointer ContentStart();
        Pointer ContentEnd();
        Pointer ElementStart();
        Pointer ElementEnd();
        virtual void OnDisconnectVisualChildren();
        static double DefaultFontSize();
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight();
        static winrt::Windows::UI::Text::FontStretch DefaultFontStretch();
        static bool DefaultAllowFocusOnInteraction();
        static bool DefaultIsTextScaleFactorEnabled();
        void changed(Property const&) override;
        void invalidate();
        Target self();
        Xaml::FrameworkElement host();
        hstring name;
        weak_ref<Target> parent;
        weak_ref<Xaml::XamlRoot> root;
        int32_t first{}, last{};
    };
}

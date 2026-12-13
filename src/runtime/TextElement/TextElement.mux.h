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
        hstring Name() { return name; }
        Object FindName(hstring const& key);
        Xaml::XamlRoot XamlRoot();
        void XamlRoot(Xaml::XamlRoot const& value) { root = value; }
        Pointer ContentStart();
        Pointer ContentEnd();
        Pointer ElementStart();
        Pointer ElementEnd();
        virtual void OnDisconnectVisualChildren() {}
        static double DefaultFontSize() { return 14; }
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight() { return { 400 }; }
        static auto DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }
        static bool DefaultAllowFocusOnInteraction() { return true; }
        static bool DefaultIsTextScaleFactorEnabled() { return true; }
        void changed(Property const&) override { invalidate(); }
        void invalidate();
        Target self() { return get_strong().as<Target>(); }
        Xaml::FrameworkElement host();
        hstring name;
        weak_ref<Target> parent;
        weak_ref<Xaml::XamlRoot> root;
        int32_t first{}, last{};
    };
}

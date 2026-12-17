// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.FindNextElementOptions.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    Xaml::DependencyObject FindNextElementOptions::SearchRoot() { return root.get(); }

    void FindNextElementOptions::SearchRoot(Xaml::DependencyObject const& value) { root.set(value); }

    FindNextElementOptions::Rect FindNextElementOptions::ExclusionRect() { return excluded; }

    void FindNextElementOptions::ExclusionRect(Rect const& value) { excluded = value; }

    FindNextElementOptions::Rect FindNextElementOptions::HintRect() { return hint; }

    void FindNextElementOptions::HintRect(Rect const& value) { hint = value; }

    FindNextElementOptions::Strategy FindNextElementOptions::XYFocusNavigationStrategyOverride() { return strategy; }

    void FindNextElementOptions::XYFocusNavigationStrategyOverride(Strategy value) { strategy = value; }
}

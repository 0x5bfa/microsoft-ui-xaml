// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SemanticZoomLocation.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::Windows::Foundation::IInspectable SemanticZoomLocation::Item() { return item.get(); }

    void SemanticZoomLocation::Item(IInspectable const& value) { item.set(value); }

    SemanticZoomLocation::Rect SemanticZoomLocation::Bounds() { return bounds; }

    void SemanticZoomLocation::Bounds(Rect const& value) { bounds = value; }
}

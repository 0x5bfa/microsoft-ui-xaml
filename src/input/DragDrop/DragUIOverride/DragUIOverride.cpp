// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DragUIOverride.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    hstring DragUIOverride::Caption() { return content.Caption(); }

    void DragUIOverride::Caption(hstring const& value) { content.Caption(value); }

    void DragUIOverride::Clear() { content.Clear(); }

    bool DragUIOverride::IsContentVisible() { return content.IsContentVisible(); }

    void DragUIOverride::IsContentVisible(bool value) { content.IsContentVisible(value); }

    bool DragUIOverride::IsCaptionVisible() { return content.IsCaptionVisible(); }

    void DragUIOverride::IsCaptionVisible(bool value) { content.IsCaptionVisible(value); }

    bool DragUIOverride::IsGlyphVisible() { return content.IsGlyphVisible(); }

    void DragUIOverride::IsGlyphVisible(bool value) { content.IsGlyphVisible(value); }
}

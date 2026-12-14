// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Glyphs.mux.g.h"
#include <dwrite.h>

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Glyphs : generated::GlyphsT<Glyphs>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        static bool DefaultIsColorFontEnabled() { return true; }
        using generated::GlyphsT<Glyphs>::FontUri;
        void FontUri(Uri const& uri)
        {
            if (!uri) throw hresult_invalid_argument();
            SetValue(FontUriProperty(), uri);
        }
        void local_write(Property const&, bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        void paint(Surface&, Rect const&, double opacity) override;
        bool contains(float x, float y);

    private:
        struct Run;
        void layout();
        com_ptr<IDWriteFontFace> face;
        std::shared_ptr<Run> run;
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Documents/Glyphs/Glyphs.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include <appmodel.h>
#include <charconv>
#include <cwctype>
#include <d2d1_3.h>
#include <dwrite_3.h>
#include <shlwapi.h>
#include <winrt/Windows.Storage.h>

#pragma comment(lib, "shlwapi.lib")

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    namespace
    {
        using Uri = winrt::Windows::Foundation::Uri;

        IDWriteFactory4* factory()
        {
            static auto shared = []
            {
                com_ptr<IDWriteFactory4> value;
                check_hresult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory4),
                    reinterpret_cast<::IUnknown**>(value.put())));
                return value;
            }();
            return shared.get();
        }

        // Like other local XAML assets, unpackaged application resources
        // are relative to the executable, never the current directory.
        std::wstring local_path(Uri const& uri)
        {
            std::wstring path(32768, 0);
            if (uri.SchemeName() == L"file")
            {
                DWORD length = DWORD(path.size());
                std::wstring address{ uri.AbsoluteUri() };
                address.resize(std::min(address.find_first_of(L"?#"), address.size()));
                check_hresult(PathCreateFromUrlW(address.c_str(), path.data(), &length, 0));
                path.resize(length);
                return path;
            }

            std::wstring relative{ Uri::UnescapeComponent(uri.Path()) };
            relative.erase(0, relative.find_first_not_of(L'/'));
            std::replace(relative.begin(), relative.end(), L'/', L'\\');
            if (relative.starts_with(L"\\") || relative.find(L':') != std::wstring::npos ||
                (L"\\" + relative + L"\\").find(L"\\..\\") != std::wstring::npos)
                throw hresult_invalid_argument();
            if (uri.SchemeName() == L"ms-appx")
            {
                UINT32 length = UINT32(path.size());
                auto status = GetCurrentPackagePath(&length, path.data());
                if (status == APPMODEL_ERROR_NO_PACKAGE)
                {
                    auto count = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
                    if (!count || count >= path.size()) throw_last_error();
                    path.resize(path.rfind(L'\\', count));
                }
                else
                {
                    check_win32(status);
                    path.resize(length - 1);
                }
            }
            else if (uri.SchemeName() == L"ms-appdata")
            {
                auto data = winrt::Windows::Storage::ApplicationData::Current();
                if (relative.starts_with(L"local\\")) path = data.LocalFolder().Path();
                else if (relative.starts_with(L"roaming\\")) path = data.RoamingFolder().Path();
                else if (relative.starts_with(L"temp\\")) path = data.TemporaryFolder().Path();
                else throw hresult_invalid_argument();
                relative.erase(0, relative.find(L'\\') + 1);
            }
            else throw hresult_invalid_argument();
            return path + L"\\" + relative;
        }

        com_ptr<IDWriteFontFace> open_face(Uri const& uri, Media::StyleSimulations simulations)
        {
            auto path = local_path(uri);
            com_ptr<IDWriteFontFile> file;
            check_hresult(factory()->CreateFontFileReference(path.c_str(), nullptr, file.put()));
            BOOL supported{};
            DWRITE_FONT_FILE_TYPE fileType{};
            DWRITE_FONT_FACE_TYPE faceType{};
            UINT32 count{};
            check_hresult(file->Analyze(&supported, &fileType, &faceType, &count));
            if (!supported) throw hresult_error(DWRITE_E_FILEFORMAT);
            UINT32 index{};
            auto fragment = uri.Fragment();
            if (fragment.size() > 1)
            {
                auto digits = to_string(std::wstring_view(fragment).substr(1));
                UINT32 value{};
                auto end = digits.data() + digits.size();
                auto result = std::from_chars(digits.data(), end, value);
                if (result.ec == std::errc{} && result.ptr == end) index = value;
            }
            if (index >= count) throw hresult_invalid_argument();
            auto raw = file.get();
            com_ptr<IDWriteFontFace> face;
            check_hresult(factory()->CreateFontFace(faceType, 1, &raw, index,
                DWRITE_FONT_SIMULATIONS(simulations), face.put()));
            return face;
        }

        // Indices contains semicolon-separated glyphs. A leading (n:m)
        // maps n UTF-16 code units to the next m explicitly indexed glyphs.
        struct IndicesReader
        {
            std::wstring_view remaining;

            void space()
            {
                while (!remaining.empty() && std::iswspace(remaining.front())) remaining.remove_prefix(1);
            }

            bool take(wchar_t ch)
            {
                space();
                if (!remaining.starts_with(ch)) return false;
                remaining.remove_prefix(1);
                space();
                return true;
            }

            bool omitted() const { return remaining.empty() || remaining.front() == L',' || remaining.front() == L';'; }

            template<class T> T number()
            {
                auto n = remaining.find_first_of(L",;:) \r\n\t");
                auto token = remaining.substr(0, n);
                if (token.empty()) throw hresult_invalid_argument();
                remaining.remove_prefix(token.size());
                if (token.front() == L'+') token.remove_prefix(1);
                auto text = to_string(token);
                T value{};
                auto end = text.data() + text.size();
                auto result = std::from_chars(text.data(), end, value);
                if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(double(value)))
                    throw hresult_invalid_argument();
                space();
                return value;
            }
        };
    }

    struct Glyphs::Run
    {
        com_ptr<IDWriteFontFace> face;
        float em{};
        Size size{};
        D2D1_RECT_F content{}, ink{};
        D2D1_POINT_2F origin{};
        std::vector<UINT16> indices;
        std::vector<float> advances;
        std::vector<DWRITE_GLYPH_OFFSET> offsets;

        void build(std::wstring_view text, std::wstring_view spec, float x, std::optional<float> y)
        {
            DWRITE_FONT_METRICS metrics{};
            face->GetMetrics(&metrics);
            if (!metrics.designUnitsPerEm) throw hresult_invalid_argument();
            auto scale = em / metrics.designUnitsPerEm;
            origin = { x, y.value_or(metrics.ascent * scale) };
            size.Height = (metrics.ascent + metrics.descent) * scale;

            size_t pos{};
            auto append = [&](UINT16 index, std::optional<float> advance, float u, float v)
            {
                if (index == 0xffff)
                {
                    if (pos >= text.size()) throw hresult_invalid_argument();
                    UINT32 code = text[pos];
                    check_hresult(face->GetGlyphIndices(&code, 1, &index));
                }
                DWRITE_GLYPH_METRICS glyph{};
                check_hresult(face->GetDesignGlyphMetrics(&index, 1, &glyph));
                auto natural = glyph.advanceWidth * scale;
                auto width = advance ? *advance * em / 100 : natural;

                // The alignment box uses explicit advances. The hit rectangle
                // uses design widths and the first glyph's baseline instead.
                auto left = origin.x + size.Width + u * em / 100;
                auto baseline = origin.y - v * em / 100;
                auto top = baseline - metrics.ascent * scale;
                auto outline = D2D1::RectF(left + glyph.leftSideBearing * scale,
                    baseline + (glyph.topSideBearing - glyph.verticalOriginY) * scale,
                    left + natural - glyph.rightSideBearing * scale,
                    baseline + (float(glyph.advanceHeight) - glyph.verticalOriginY - glyph.bottomSideBearing) * scale);
                if (indices.empty())
                {
                    content = D2D1::RectF(left, top, left + natural, top + size.Height);
                    ink = outline;
                }
                else
                {
                    content.left = std::min(content.left, left);
                    content.right = std::max(content.right, left + natural);
                    ink.left = std::min(ink.left, outline.left);
                    ink.top = std::min(ink.top, outline.top);
                    ink.right = std::max(ink.right, outline.right);
                    ink.bottom = std::max(ink.bottom, outline.bottom);
                }
                size.Width += width;
                indices.push_back(index);
                advances.push_back(width);
                offsets.push_back({ u * em / 100, v * em / 100 });
            };

            IndicesReader reader{ spec };
            reader.space();
            while (!reader.remaining.empty())
            {
                UINT16 chars = 1, glyphs = 1;
                if (reader.take(L'('))
                {
                    chars = reader.number<UINT16>();
                    if (reader.take(L':')) glyphs = reader.number<UINT16>();
                    if (!chars || !glyphs || !reader.take(L')')) throw hresult_invalid_argument();
                }
                for (unsigned i = 0; i < glyphs; ++i)
                {
                    if (i && !reader.take(L';')) throw hresult_invalid_argument();
                    UINT16 index = reader.omitted() ? 0xffff : reader.number<UINT16>();
                    if (index == 0xffff && (chars != 1 || glyphs != 1)) throw hresult_invalid_argument();
                    std::optional<float> advance;
                    float u{}, v{};
                    if (reader.take(L',') && !reader.omitted()) advance = reader.number<float>();
                    if (reader.take(L',') && !reader.omitted()) u = reader.number<float>();
                    if (reader.take(L',') && !reader.omitted()) v = reader.number<float>();
                    append(index, advance, u, v);
                }
                pos += chars;
                if (!reader.remaining.empty() && !reader.take(L';')) throw hresult_invalid_argument();
            }
            for (; pos < text.size(); ++pos) append(0xffff, {}, 0, 0);
            if (indices.empty()) size = {};
        }

        void draw(ID2D1RenderTarget* target, ID2D1Brush* foreground, D2D1_POINT_2F start,
            bool color, UINT32 palette, float alpha) const
        {
            DWRITE_GLYPH_RUN glyphs{ face.get(), em, UINT32(indices.size()), indices.data(),
                advances.data(), offsets.data(), FALSE, 0 };
            com_ptr<IDWriteColorGlyphRunEnumerator1> layers;
            com_ptr<ID2D1DeviceContext4> extended;
            if (color)
            {
                auto formats = DWRITE_GLYPH_IMAGE_FORMATS_TRUETYPE | DWRITE_GLYPH_IMAGE_FORMATS_CFF |
                    DWRITE_GLYPH_IMAGE_FORMATS_COLR;
                if (SUCCEEDED(target->QueryInterface(__uuidof(ID2D1DeviceContext4), extended.put_void())))
                    formats |= DWRITE_GLYPH_IMAGE_FORMATS_PNG | DWRITE_GLYPH_IMAGE_FORMATS_JPEG |
                        DWRITE_GLYPH_IMAGE_FORMATS_TIFF | DWRITE_GLYPH_IMAGE_FORMATS_PREMULTIPLIED_B8G8R8A8 |
                        DWRITE_GLYPH_IMAGE_FORMATS_SVG;
                auto hr = factory()->TranslateColorGlyphRun(start, &glyphs, nullptr, formats,
                    DWRITE_MEASURING_MODE_NATURAL, nullptr, palette, layers.put());
                if (hr != DWRITE_E_NOCOLOR) check_hresult(hr);
            }
            if (!layers)
            {
                target->DrawGlyphRun(start, &glyphs, foreground);
                return;
            }
            com_ptr<ID2D1SolidColorBrush> ink;
            for (;;)
            {
                BOOL more{};
                check_hresult(layers->MoveNext(&more));
                if (!more) break;
                DWRITE_COLOR_GLYPH_RUN1 const* layer{};
                check_hresult(layers->GetCurrentRun(&layer));
                D2D1_POINT_2F baseline{ layer->baselineOriginX, layer->baselineOriginY };
                switch (layer->glyphImageFormat)
                {
                case DWRITE_GLYPH_IMAGE_FORMATS_PNG:
                case DWRITE_GLYPH_IMAGE_FORMATS_JPEG:
                case DWRITE_GLYPH_IMAGE_FORMATS_TIFF:
                case DWRITE_GLYPH_IMAGE_FORMATS_PREMULTIPLIED_B8G8R8A8:
                    extended->DrawColorBitmapGlyphRun(layer->glyphImageFormat, baseline, &layer->glyphRun, layer->measuringMode);
                    break;
                case DWRITE_GLYPH_IMAGE_FORMATS_SVG:
                    extended->DrawSvgGlyphRun(baseline, &layer->glyphRun, foreground, nullptr, palette, layer->measuringMode);
                    break;
                default:
                    ID2D1Brush* brush = foreground;
                    if (layer->paletteIndex != 0xffff)
                    {
                        auto rgba = layer->runColor;
                        rgba.a *= alpha;
                        if (ink) ink->SetColor(rgba);
                        else check_hresult(target->CreateSolidColorBrush(rgba, ink.put()));
                        brush = ink.get();
                    }
                    target->DrawGlyphRun(baseline, &layer->glyphRun, brush, layer->measuringMode);
                    break;
                }
            }
        }
    };

    void Glyphs::local_write(Property const& property, bool clear)
    {
        FrameworkElement::local_write(property, clear);
        // Setting OriginY to zero changes the baseline even when the DP's
        // numeric value has not changed.
        if (&property == &OriginYDescriptor)
        {
            run.reset();
            InvalidateMeasure();
        }
    }

    void Glyphs::replaced(Property const& property, Object const& old, Object const& next)
    {
        if (&property == &FontUriDescriptor || &property == &StyleSimulationsDescriptor) face = nullptr;
        if (&property == &FontUriDescriptor || &property == &StyleSimulationsDescriptor ||
            &property == &FontRenderingEmSizeDescriptor || &property == &UnicodeStringDescriptor ||
            &property == &IndicesDescriptor || &property == &OriginXDescriptor || &property == &OriginYDescriptor)
        {
            run.reset();
            InvalidateMeasure();
        }
        FrameworkElement::replaced(property, old, next);
    }

    void Glyphs::layout()
    {
        if (run) return;
        auto uri = FontUri();
        auto em = float(FontRenderingEmSize());
        if (!uri || !(em > 0) || !std::isfinite(em)) return;
        try
        {
            if (!face) face = open_face(uri, StyleSimulations());
            auto value = std::make_shared<Run>();
            value->face = face;
            value->em = em;
            std::optional<float> baseline;
            if (ReadLocalValue(OriginYProperty()) != mux::runtime::unset_value() ||
                styled.contains(&OriginYDescriptor) || OriginY() != 0) baseline = float(OriginY());
            value->build(UnicodeString(), Indices(), float(OriginX()), baseline);
            run = std::move(value);
        }
        catch (hresult_error const& error)
        {
            // Unavailable fonts and incomplete indices produce an empty run
            // until a subsequent layout can resolve the face and cluster map.
            if (error.code() == E_OUTOFMEMORY) throw;
        }
    }

    Glyphs::Size Glyphs::MeasureOverride(Size const&)
    {
        layout();
        return run ? run->size : Size{};
    }

    bool Glyphs::contains(float x, float y)
    {
        layout();
        if (!run) return x >= 0 && x < bounds.Width && y >= 0 && y < bounds.Height;
        auto const& area = run->content;
        return x >= area.left && x < area.right && y >= area.top && y < area.bottom;
    }

    void Glyphs::paint(Surface& surface, Rect const& rect, double opacity)
    {
        auto brush = Fill();
        if (!brush) return;
        layout();
        if (!run || run->indices.empty()) return;
        // A zero advance or a negative side bearing can put ink outside
        // the element's layout slot. Size the composition surface to fit it.
        auto left = std::min(0.f, std::floor(run->ink.left));
        auto top = std::min(0.f, std::floor(run->ink.top));
        auto right = std::max(rect.Width, std::ceil(run->ink.right));
        auto bottom = std::max(rect.Height, std::ceil(run->ink.bottom));
        Surface::Fill fill{ { rect.X + left, rect.Y + top, right - left, bottom - top } };
        fill.draw = [value = run, left, top, color = IsColorFontEnabled(), palette = UINT32(ColorFontPaletteIndex()),
            alpha = float(opacity * brush.Opacity())](ID2D1RenderTarget* target, ID2D1Brush* ink)
        {
            value->draw(target, ink, { value->origin.x - left, value->origin.y - top }, color, palette, alpha);
        };
        surface.shape(fill, brush, opacity);
    }

    bool Glyphs::DefaultIsColorFontEnabled() { return true; }

    void Glyphs::FontUri(Uri const& uri)
    {
        if (!uri) throw hresult_invalid_argument();
        SetValue(FontUriProperty(), uri);
    }
}

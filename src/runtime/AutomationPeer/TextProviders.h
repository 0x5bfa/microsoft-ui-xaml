// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Provider.h"

namespace mux::runtime
{
    using Range = patterns::ITextRangeProvider;
    using NativeRange = com_ptr<::ITextRangeProvider>;
    using Endpoint = automation::Text::TextPatternRangeEndpoint;
    using Unit = automation::Text::TextUnit;

    inline NativeRange native_range(ProviderTarget const& target, Range const& range);

    // Text ranges are stateful. Keep the actual projected range for subsequent
    // endpoint operations, while validating its host just like a fragment.
    struct TextRange : implements<TextRange, ::ITextRangeProvider2, IProjectionSource, non_agile, no_weak_ref>,
        ProviderTarget
    {
        Range range;
        patterns::ITextRangeProvider2 extended;

        TextRange(ProviderTarget const& target, Range const& value) :
            ProviderTarget(target), range(value), extended(value.try_as<patterns::ITextRangeProvider2>()) {}

        void* find_interface(guid const& id) const noexcept override
        {
            if (is_guid_of<::ITextRangeProvider>(id))
                return implements_type::find_interface(guid_of<::ITextRangeProvider2>());
            if (is_guid_of<::ITextRangeProvider2>(id) && !extended) return nullptr;
            return implements_type::find_interface(id);
        }

        template<class F> HRESULT call(F&& f) noexcept
        {
            return with_peer([&](AutomationConnection&, Peer const&) { f(); });
        }

        template<class T, class F> HRESULT read(T* result, F&& f) noexcept
        {
            if (!result) return E_POINTER;
            *result = {};
            return with_peer([&](AutomationConnection& live, Peer const&)
            {
                auto value = f(live);
                if constexpr (std::is_same_v<decltype(value), Range>) *result = native_range(*this, value).detach();
                else *result = value;
            });
        }

        HRESULT STDMETHODCALLTYPE GetProjection(::IUnknown** result) noexcept final
        {
            return read(result, [&](auto&) { return range.as<::IUnknown>().detach(); });
        }

        HRESULT STDMETHODCALLTYPE Clone(::ITextRangeProvider** result) noexcept final
        {
            return read(result, [&](auto&) { return range.Clone(); });
        }

        HRESULT STDMETHODCALLTYPE Compare(::ITextRangeProvider* other, BOOL* result) noexcept final
        {
            return read(result, [&](auto&) { return range.Compare(projection<Range>(other)); });
        }

        HRESULT STDMETHODCALLTYPE CompareEndpoints(::TextPatternRangeEndpoint edge, ::ITextRangeProvider* other,
            ::TextPatternRangeEndpoint otherEdge, int* result) noexcept final
        {
            return read(result, [&](auto&)
            {
                return range.CompareEndpoints(Endpoint(edge), projection<Range>(other), Endpoint(otherEdge));
            });
        }

        HRESULT STDMETHODCALLTYPE ExpandToEnclosingUnit(::TextUnit unit) noexcept final
        {
            return call([&] { range.ExpandToEnclosingUnit(Unit(unit)); });
        }

        HRESULT STDMETHODCALLTYPE FindAttribute(TEXTATTRIBUTEID id, VARIANT value, BOOL backward,
            ::ITextRangeProvider** result) noexcept final
        {
            return read(result, [&](auto&)
            {
                return range.FindAttribute(id, projected_value(value), backward != FALSE);
            });
        }

        HRESULT STDMETHODCALLTYPE FindText(BSTR text, BOOL backward, BOOL ignoreCase,
            ::ITextRangeProvider** result) noexcept final
        {
            return read(result, [&](auto&)
            {
                return range.FindText(from_bstr(text), backward != FALSE, ignoreCase != FALSE);
            });
        }

        HRESULT STDMETHODCALLTYPE GetAttributeValue(TEXTATTRIBUTEID id, VARIANT* result) noexcept final
        {
            if (!result) return E_POINTER;
            VariantInit(result);
            return with_peer([&](AutomationConnection& live, Peer const&)
            {
                Object attribute{ nullptr };
                try { attribute = range.GetAttributeValue(id); }
                catch (hresult_error const& error)
                {
                    // External managed providers can throw NotSupportedException.
                    if (error.code() != HRESULT(0x80131515) && error.code() != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED) &&
                        error.code() != HRESULT(UIA_E_NOTSUPPORTED)) throw;
                }

                Variant value;
                if (attribute && attribute == unset_value())
                {
                    com_ptr<::IUnknown> mixed;
                    check_hresult(UiaGetReservedMixedAttributeValue(mixed.put()));
                    value.object(mixed.detach());
                }
                else if (attribute && id == UIA_LinkAttributeId)
                    value.object(native_range(*this, attribute.as<Range>()).detach());
                else if (attribute && id == UIA_TabsAttributeId)
                    value.array(VT_R8, doubles(attribute.as<winrt::Windows::Foundation::Collections::IVectorView<double>>()));
                else if (attribute && id == UIA_AnnotationTypesAttributeId)
                    value.array(VT_I4, integers(attribute.as<winrt::Windows::Foundation::Collections::IVectorView<int32_t>>()));
                else if (attribute && id == UIA_AnnotationObjectsAttributeId)
                    value.array(VT_UNKNOWN, providers(live, attribute.as<winrt::Windows::Foundation::Collections::IVectorView<Peer>>()));
                else value.set(attribute);

                if (value.vt == VT_EMPTY)
                {
                    com_ptr<::IUnknown> unsupported;
                    check_hresult(UiaGetReservedNotSupportedValue(unsupported.put()));
                    value.object(unsupported.detach());
                }
                value.detach_to(result);
            });
        }

        HRESULT STDMETHODCALLTYPE GetBoundingRectangles(SAFEARRAY** result) noexcept final
        {
            return read(result, [&](auto&)
            {
                // ITextRangeProvider returns screen coordinates, including DPI.
                com_array<double> rects;
                range.GetBoundingRectangles(rects);
                if (rects.size() % 4) throw hresult_invalid_argument();
                return doubles(rects);
            });
        }

        HRESULT STDMETHODCALLTYPE GetEnclosingElement(::IRawElementProviderSimple** result) noexcept final
        {
            return read(result, [&](auto& live) { return live.provider(range.GetEnclosingElement()).detach(); });
        }

        HRESULT STDMETHODCALLTYPE GetText(int maxLength, BSTR* result) noexcept final
        {
            return read(result, [&](auto&) { return string_value(range.GetText(maxLength)); });
        }

        HRESULT STDMETHODCALLTYPE Move(::TextUnit unit, int count, int* result) noexcept final
        {
            return read(result, [&](auto&) { return range.Move(Unit(unit), count); });
        }

        HRESULT STDMETHODCALLTYPE MoveEndpointByUnit(::TextPatternRangeEndpoint edge, ::TextUnit unit,
            int count, int* result) noexcept final
        {
            return read(result, [&](auto&) { return range.MoveEndpointByUnit(Endpoint(edge), Unit(unit), count); });
        }

        HRESULT STDMETHODCALLTYPE MoveEndpointByRange(::TextPatternRangeEndpoint edge,
            ::ITextRangeProvider* other, ::TextPatternRangeEndpoint otherEdge) noexcept final
        {
            return call([&] { range.MoveEndpointByRange(Endpoint(edge), projection<Range>(other), Endpoint(otherEdge)); });
        }

        HRESULT STDMETHODCALLTYPE Select() noexcept final { return call([&] { range.Select(); }); }
        HRESULT STDMETHODCALLTYPE AddToSelection() noexcept final { return call([&] { range.AddToSelection(); }); }
        HRESULT STDMETHODCALLTYPE RemoveFromSelection() noexcept final { return call([&] { range.RemoveFromSelection(); }); }

        HRESULT STDMETHODCALLTYPE ScrollIntoView(BOOL alignToTop) noexcept final
        {
            return call([&] { range.ScrollIntoView(alignToTop != FALSE); });
        }

        HRESULT STDMETHODCALLTYPE GetChildren(SAFEARRAY** result) noexcept final
        {
            return read(result, [&](auto& live) { return providers(live, range.GetChildren()); });
        }

        HRESULT STDMETHODCALLTYPE ShowContextMenu() noexcept final
        {
            return call([&]
            {
                if (!extended) throw hresult_no_interface();
                extended.ShowContextMenu();
            });
        }
    };

    inline NativeRange native_range(ProviderTarget const& target, Range const& range)
    {
        if (!range) return {};
        return make<TextRange>(target, range);
    }

    template<class Native, class Projected, Pattern Kind>
    struct TextAdapter : PatternAdapter<TextAdapter<Native, Projected, Kind>, Native, Projected, Kind>
    {
        using Adapter = PatternAdapter<TextAdapter, Native, Projected, Kind>;
        using Extended = std::conditional_t<std::is_same_v<Native, ::ITextProvider>,
            TextAdapter<::ITextProvider2, patterns::ITextProvider2, Kind>, void>;
        using Adapter::Adapter;

        void* find_interface(guid const& id) const noexcept override
        {
            if (is_guid_of<::ITextProvider>(id)) return Adapter::find_interface(guid_of<Native>());
            return Adapter::find_interface(id);
        }

        template<class T, class F> HRESULT ranges(T* result, F&& f) noexcept
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return this->call([&](Projected const& p)
            {
                auto value = f(p);
                if constexpr (std::is_same_v<decltype(value), Range>) *result = native_range(*this, value).detach();
                else
                {
                    *result = native_array(VT_UNKNOWN, value, [&](Array& array, LONG index, Range const& item)
                    {
                        array.put(index, native_range(*this, item).get());
                    });
                }
            });
        }

        HRESULT STDMETHODCALLTYPE GetSelection(SAFEARRAY** result) noexcept
        {
            return ranges(result, [](auto const& p) { return p.GetSelection(); });
        }

        HRESULT STDMETHODCALLTYPE GetVisibleRanges(SAFEARRAY** result) noexcept
        {
            return ranges(result, [](auto const& p) { return p.GetVisibleRanges(); });
        }

        HRESULT STDMETHODCALLTYPE RangeFromChild(::IRawElementProviderSimple* child, ::ITextRangeProvider** result) noexcept
        {
            return ranges(result, [&](auto const& p) { return p.RangeFromChild(projected_element(child)); });
        }

        HRESULT STDMETHODCALLTYPE RangeFromPoint(UiaPoint point, ::ITextRangeProvider** result) noexcept
        {
            return ranges(result, [&](auto const& p) { return p.RangeFromPoint({ float(point.x), float(point.y) }); });
        }

        HRESULT STDMETHODCALLTYPE get_DocumentRange(::ITextRangeProvider** result) noexcept
        {
            return ranges(result, [](auto const& p) { return p.DocumentRange(); });
        }

        HRESULT STDMETHODCALLTYPE get_SupportedTextSelection(::SupportedTextSelection* result) noexcept
        {
            return this->read(result, [](auto const& p) { return p.SupportedTextSelection(); });
        }

        HRESULT STDMETHODCALLTYPE RangeFromAnnotation(::IRawElementProviderSimple* annotation,
            ::ITextRangeProvider** result) noexcept
        {
            return ranges(result, [&](auto const& p) { return p.RangeFromAnnotation(projected_element(annotation)); });
        }

        HRESULT STDMETHODCALLTYPE GetCaretRange(BOOL* active, ::ITextRangeProvider** result) noexcept
        {
            if (!active) return E_POINTER;
            *active = FALSE;
            bool isActive{};
            auto hr = ranges(result, [&](auto const& p) { return p.GetCaretRange(isActive); });
            if (SUCCEEDED(hr)) *active = isActive;
            return hr;
        }

        HRESULT STDMETHODCALLTYPE GetActiveComposition(::ITextRangeProvider** result) noexcept
        {
            return ranges(result, [](auto const& p) { return p.GetActiveComposition(); });
        }

        HRESULT STDMETHODCALLTYPE GetConversionTarget(::ITextRangeProvider** result) noexcept
        {
            return ranges(result, [](auto const& p) { return p.GetConversionTarget(); });
        }
    };

    using TextPattern = TextAdapter<::ITextProvider, patterns::ITextProvider, Pattern::Text>;
    using Text2Pattern = TextAdapter<::ITextProvider2, patterns::ITextProvider2, Pattern::Text2>;
    using TextEditPattern = TextAdapter<::ITextEditProvider, patterns::ITextEditProvider, Pattern::TextEdit>;

    struct TextChildPattern : PatternAdapter<TextChildPattern, ::ITextChildProvider, patterns::ITextChildProvider, Pattern::TextChild>
    {
        using PatternAdapter::PatternAdapter;

        HRESULT STDMETHODCALLTYPE get_TextContainer(::IRawElementProviderSimple** result) noexcept final
        {
            return read(result, &Provider::TextContainer);
        }

        HRESULT STDMETHODCALLTYPE get_TextRange(::ITextRangeProvider** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            return call([&](auto const& p) { *result = native_range(*this, p.TextRange()).detach(); });
        }
    };
}

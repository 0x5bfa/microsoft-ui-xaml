// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include <dwrite_1.h>

namespace mux::runtime
{
    namespace docs = xaml::Documents;
    using Position = docs::TextPointer;
    using Direction = docs::LogicalDirection;

    void text_changed(xaml::FrameworkElement const&);

    struct TextContent
    {
        struct Section
        {
            winrt::weak_ref<docs::TextElement> element;
            DWRITE_TEXT_RANGE range;
        };
        std::vector<Section> sections;
        // TextPointer positions count opening and closing element boundaries.
        // DirectWrite consumes UTF-16 offsets. Keep a mapping between the two.
        std::vector<uint32_t> offsets{ 0 };
        std::wstring text;
        void append(docs::TextElement const&);
        void append(std::wstring_view);
        int32_t end() const { return int32_t(offsets.size() - 1); }
        uint32_t index(int32_t symbol) const { return offsets[std::clamp(symbol, 0, end())]; }
        int32_t position(uint32_t index) const
        {
            return int32_t(std::lower_bound(offsets.begin(), offsets.end(), index) - offsets.begin());
        }
        Object find(std::wstring_view name) const;
        void format(IDWriteTextLayout* layout) const;
    };
}

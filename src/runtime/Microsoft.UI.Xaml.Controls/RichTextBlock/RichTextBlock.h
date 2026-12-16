// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RichTextBlock.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RichTextBlock : generated::RichTextBlockT<RichTextBlock>
    {
        RichTextBlock()
        {
            // The text presenter copies these objects during layout. Keep
            // the default instances stable across successive measure passes.
            initialize(FontFamilyDescriptor, mux::runtime::box(DefaultFontFamily()));
            initialize(ForegroundDescriptor, mux::runtime::box(DefaultForeground()));
        }
        Peer OnCreateAutomationPeer() override;
        using Position = Documents::TextPointer;
        using Highlights = winrt::Windows::Foundation::Collections::IVector<Documents::TextHighlighter>;
        static double DefaultFontSize() { return 14; }
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight() { return { 400 }; }
        static auto DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }
        static auto DefaultTextWrapping() { return Xaml::TextWrapping::Wrap; }
        static bool DefaultIsColorFontEnabled() { return true; }
        static bool DefaultIsTextScaleFactorEnabled() { return true; }
        static bool DefaultIsTextSelectionEnabled() { return true; }
        static Media::FontFamily DefaultFontFamily() { return Media::FontFamily::XamlAutoFontFamily(); }
        static Media::Brush DefaultForeground() { return Media::SolidColorBrush({ 255, 0, 0, 0 }); }
        Documents::BlockCollection Blocks();
        Position ContentStart() { return presenter().ContentStart(); }
        Position ContentEnd() { return presenter().ContentEnd(); }
        Position SelectionStart() { return presenter().SelectionStart(); }
        Position SelectionEnd() { return presenter().SelectionEnd(); }
        double BaselineOffset() { return presenter().BaselineOffset(); }
        Highlights TextHighlighters() { return presenter().TextHighlighters(); }
        void SelectAll() { presenter().SelectAll(); }
        void Select(Position const& start, Position const& end) { presenter().Select(start, end); }
        void CopySelectionToClipboard() { presenter().CopySelectionToClipboard(); }
        Position GetPositionFromPoint(winrt::Windows::Foundation::Point const&);
        Controls::TextBlock presenter();
        void refresh_text();
        void changed(Property const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        mux::runtime::tracker_ref<Documents::BlockCollection> blocks{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> body{ tracking };
        uint32_t revision{};
        uint32_t visible{};
    };
}

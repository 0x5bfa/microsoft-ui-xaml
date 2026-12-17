// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RichTextBlock.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RichTextBlock : generated::RichTextBlockT<RichTextBlock>
    {
        RichTextBlock();
        Peer OnCreateAutomationPeer() override;
        using Position = Documents::TextPointer;
        using Highlights = winrt::Windows::Foundation::Collections::IVector<Documents::TextHighlighter>;
        static double DefaultFontSize();
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight();
        static winrt::Windows::UI::Text::FontStretch DefaultFontStretch();
        static Xaml::TextWrapping DefaultTextWrapping();
        static bool DefaultIsColorFontEnabled();
        static bool DefaultIsTextScaleFactorEnabled();
        static bool DefaultIsTextSelectionEnabled();
        static Media::FontFamily DefaultFontFamily();
        static Media::Brush DefaultForeground();
        Documents::BlockCollection Blocks();
        Position ContentStart();
        Position ContentEnd();
        Position SelectionStart();
        Position SelectionEnd();
        double BaselineOffset();
        Highlights TextHighlighters();
        void SelectAll();
        void Select(Position const& start, Position const& end);
        void CopySelectionToClipboard();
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

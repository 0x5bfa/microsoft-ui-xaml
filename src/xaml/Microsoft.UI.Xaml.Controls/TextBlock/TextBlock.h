// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime { struct AlphaMask; }

#include "Controls.TextBlock.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Documents/TextElement/TextContent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBlock : generated::TextBlockT<TextBlock>
    {
        Peer OnCreateAutomationPeer() override;
        static double DefaultFontSize();
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight();
        static winrt::Windows::UI::Text::FontStretch DefaultFontStretch();
        static Xaml::TextWrapping DefaultTextWrapping();
        static Xaml::TextAlignment DefaultTextAlignment();
        static Xaml::TextAlignment DefaultHorizontalTextAlignment();
        static bool DefaultIsColorFontEnabled();
        static bool DefaultIsTextScaleFactorEnabled();
        static Media::FontFamily DefaultFontFamily();
        static Media::Brush DefaultForeground();

        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        UI::Composition::CompositionBrush GetAlphaMask();
        void render(Surface&, Rect const&, double);
        std::shared_ptr<mux::runtime::AlphaMask> mask;
        void changed(Property const&) override;
        double BaselineOffset() const;

        using Position = Documents::TextPointer;
        using Affinity = Documents::LogicalDirection;
        using Highlights = winrt::Windows::Foundation::Collections::IVector<Documents::TextHighlighter>;
        Highlights TextHighlighters();
        mux::runtime::tracker_ref<Highlights> highlights{ tracking };
        Documents::InlineCollection Inlines();
        Position ContentStart();
        Position ContentEnd();
        Position SelectionStart();
        Position SelectionEnd();
        void SelectAll();
        void Select(Position const&, Position const&);
        void CopySelectionToClipboard();
        void raise_text_event(Automation::Peers::AutomationEvents);
        void refresh_text();
        void display(mux::runtime::TextContent&&);
        mux::runtime::TextContent const& content();
        com_ptr<IDWriteTextLayout> text_layout();
        Rect character(int32_t, Affinity);
        Position pointer(int32_t, Affinity);
        Position hit_text(winrt::Windows::Foundation::Point, Documents::Hyperlink* = nullptr);
        void class_PointerPressed(Input::PointerRoutedEventArgs const&) override;
        void class_PointerMoved(Input::PointerRoutedEventArgs const&) override;
        void class_PointerReleased(Input::PointerRoutedEventArgs const&) override;
        void class_PointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void class_PointerCanceled(Input::PointerRoutedEventArgs const& e) override;
        void class_KeyDown(Input::KeyRoutedEventArgs const&) override;
        void class_LostFocus(Xaml::RoutedEventArgs const&) override;
        void focus_link(Documents::Hyperlink const&, Xaml::FocusState);
        weak_ref<Documents::Hyperlink> focusedLink, pressedLink;
        std::optional<uint32_t> pointerId;
        int32_t anchor{};
        weak_ref<Xaml::FrameworkElement> owner;
        Xaml::FrameworkElement view();
        mux::runtime::tracker_ref<Documents::InlineCollection> inlines{ tracking };
        std::optional<mux::runtime::TextContent> document;
        int32_t start{}, end{};
        uint32_t visible{};
        bool synchronizing{};
    private:
        void select_local(int32_t low, int32_t high);
        Size format(Size);
        com_ptr<IDWriteTextLayout> layout;
        Size constraint{}, desired{};
        double baseline{};
        bool trimmed{};
    };
}

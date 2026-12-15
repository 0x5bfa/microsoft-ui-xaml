// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime { struct AlphaMask; }

#include "Controls.TextBlock.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Documents/TextElement/TextContent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBlock : generated::TextBlockT<TextBlock>
    {
        Peer OnCreateAutomationPeer() override;
        static double DefaultFontSize() { return 14; }
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight() { return { 400 }; }
        static auto DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }
        static auto DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }
        static auto DefaultTextAlignment() { return Xaml::TextAlignment::Left; }
        static auto DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }
        static bool DefaultIsColorFontEnabled() { return true; }
        static bool DefaultIsTextScaleFactorEnabled() { return true; }
        static Media::FontFamily DefaultFontFamily() { return Media::FontFamily::XamlAutoFontFamily(); }
        static Media::Brush DefaultForeground() { return Media::SolidColorBrush({ 255, 0, 0, 0 }); }

        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        UI::Composition::CompositionBrush GetAlphaMask();
        void render(Surface&, Rect const&, double);
        std::shared_ptr<mux::runtime::AlphaMask> mask;
        void changed(Property const&) override;
        double BaselineOffset() const { return baseline; }

        using Position = Documents::TextPointer;
        using Affinity = Documents::LogicalDirection;
        using Highlights = winrt::Windows::Foundation::Collections::IVector<Documents::TextHighlighter>;
        Highlights TextHighlighters();
        mux::runtime::tracker_ref<Highlights> highlights{ tracking };
        Documents::InlineCollection Inlines();
        Position ContentStart() { return pointer(0, Affinity::Forward); }
        Position ContentEnd() { return pointer(content().end(), Affinity::Backward); }
        Position SelectionStart() { return pointer(start, Affinity::Forward); }
        Position SelectionEnd() { return pointer(end, Affinity::Backward); }
        void SelectAll() { Select(ContentStart(), ContentEnd()); }
        void Select(Position const&, Position const&);
        void CopySelectionToClipboard();
        void raise_text_event(Automation::Peers::AutomationEvents);
        void refresh_text();
        void display(mux::runtime::TextContent&&);
        mux::runtime::TextContent const& content();
        com_ptr<IDWriteTextLayout> text_layout()
        {
            if (!layout) format(bounds.Width > 0 ? RenderSize() : Size{ INFINITY, INFINITY });
            return layout;
        }
        Rect character(int32_t, Affinity);
        Position pointer(int32_t, Affinity);
        Position hit_text(winrt::Windows::Foundation::Point, Documents::Hyperlink* = nullptr);
        void class_PointerPressed(Input::PointerRoutedEventArgs const&) override;
        void class_PointerMoved(Input::PointerRoutedEventArgs const&) override;
        void class_PointerReleased(Input::PointerRoutedEventArgs const&) override;
        void class_PointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void class_PointerCanceled(Input::PointerRoutedEventArgs const& e) override { class_PointerCaptureLost(e); }
        void class_KeyDown(Input::KeyRoutedEventArgs const&) override;
        void class_LostFocus(Xaml::RoutedEventArgs const&) override { focus_link(nullptr, Xaml::FocusState::Unfocused); }
        void focus_link(Documents::Hyperlink const&, Xaml::FocusState);
        weak_ref<Documents::Hyperlink> focusedLink, pressedLink;
        std::optional<uint32_t> pointerId;
        int32_t anchor{};
        weak_ref<Xaml::FrameworkElement> owner;
        Xaml::FrameworkElement view()
        {
            auto current = owner.get();
            return current ? current : self().as<Xaml::FrameworkElement>();
        }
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

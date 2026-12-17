// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.ImageBrush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation { struct UIElement; }

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct ImageBrush : generated::ImageBrushT<ImageBrush>
    {
        // The same brush may be shared across elements. The drawing callback
        // needs the current element's clip only while recording the fill.
        struct PaintScope
        {
            using Node = Xaml::implementation::UIElement;
            explicit PaintScope(Node& node) : previous(std::exchange(current, &node)) {}
            ~PaintScope() { current = previous; }
            static inline thread_local Node* current{};
            Node* previous{};
        };

        using Paint = std::function<com_ptr<ID2D1Brush>(ID2D1RenderTarget*)>;
        ~ImageBrush();
        void replaced(Property const&, Object const&, Object const&) override;
        Paint paint(winrt::Windows::Foundation::Rect const&, double opacity);

    private:
        void detach();
        void opened();
        void failed(hstring const&);
        weak_ref<Media::ImageSource> observed;
        event_token frameToken{};
        Imaging::BitmapImage::ImageOpened_revoker bitmapOpened;
        Imaging::BitmapImage::ImageFailed_revoker bitmapFailed;
        Imaging::SvgImageSource::Opened_revoker svgOpened;
        Imaging::SvgImageSource::OpenFailed_revoker svgFailed;
    };
}

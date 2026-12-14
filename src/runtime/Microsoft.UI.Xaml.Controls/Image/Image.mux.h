// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime { struct AlphaMask; }

#include "Controls.Image.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Image : generated::ImageT<Image>
    {
        Peer OnCreateAutomationPeer() override;
        static Media::Stretch DefaultStretch() { return Media::Stretch::Uniform; }
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        UI::Composition::CompositionBrush GetAlphaMask();
        winrt::Windows::Media::Casting::CastingSource GetAsCastingSource();
        void render(Surface&, Rect const&, double);
        std::shared_ptr<mux::runtime::AlphaMask> mask;
        void replaced(Property const&, Object const&, Object const&) override;
        void failed(hstring const&);
        mux::runtime::tracker_ref<Media::Brush> tint{ tracking };
    private:
        using Frame = Media::implementation::ImageSource::Frame;
        struct Sharing;
        std::shared_ptr<Sharing> sharing;
        void share_frame();
        Frame frame();
        Size scaled(Frame const&, Size);
        bool opened{};
    };
}

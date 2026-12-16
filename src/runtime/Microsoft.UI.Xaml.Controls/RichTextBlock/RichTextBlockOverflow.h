// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RichTextBlockOverflow.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RichTextBlockOverflow : generated::RichTextBlockOverflowT<RichTextBlockOverflow>
    {
        Peer OnCreateAutomationPeer() override;
        using Position = Documents::TextPointer;
        Controls::RichTextBlock ContentSource() { return source.get(); }
        Position ContentStart();
        Position ContentEnd();
        double BaselineOffset() { return body.get() ? body.get().BaselineOffset() : 0; }
        Position GetPositionFromPoint(winrt::Windows::Foundation::Point const&);
        void connect_source(Controls::RichTextBlock const&, uint32_t offset, uint32_t revision);
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        weak_ref<Controls::RichTextBlock> source;
        weak_ref<Xaml::FrameworkElement> previous;
        mux::runtime::tracker_ref<Controls::TextBlock> body{ tracking };
        uint32_t first{}, last{}, version{};
        bool dirty{ true };
    };
}

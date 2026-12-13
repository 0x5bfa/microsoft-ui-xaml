// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SystemBackdropElement.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SystemBackdropElement : generated::SystemBackdropElementT<SystemBackdropElement>
    {
        SystemBackdropElement();
        ~SystemBackdropElement();
        Size ArrangeOverride(Size const&) override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        using Link = UI::Content::ContentExternalBackdropLink;
        void synchronize();
        void disconnect();
        void release(bool detach);
        void resize_placement();
        Size arranged{};
        Link link{ nullptr };
        UI::Composition::RectangleClip clip{ nullptr };
        weak_ref<Xaml::XamlRoot> attachedRoot;
        // The DP owns the backdrop. A weak reference remains usable while
        // final release is closing the element's own tracker handles.
        weak_ref<Media::SystemBackdrop> connected;
        bool updating{}, pending{};
    };
}

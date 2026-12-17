// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PathIcon.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PathIcon : generated::PathIconT<PathIcon>
    {
        void prepare() override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void sync_path();
        Media::Brush effective_foreground();
        weak_ref<Shapes::Path> path;
        mux::runtime::tracker_ref<Media::SolidColorBrush> fallback{ tracking };
    };
}

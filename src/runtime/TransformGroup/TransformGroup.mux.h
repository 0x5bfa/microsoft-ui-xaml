// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.TransformGroup.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct TransformGroup : generated::TransformGroupT<TransformGroup>
    {
        void replacing(Property const&, Object const&, Object const&) override;
        Object initial(Property const& key) override
        {
            if (&key != &ChildrenDescriptor) return Transform::initial(key);
            if (!list.get()) list.set(Media::TransformCollection());
            return list.get();
        }
        Affine matrix() override;
        Media::Matrix Value();
        mux::runtime::tracker_ref<Media::TransformCollection> list{ tracking };
    };
}

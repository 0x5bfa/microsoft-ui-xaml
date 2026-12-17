// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TRANSFORMGROUP)
    TransformCollection::TransformCollection()
    {
        validate = [this](auto const&, auto const& next)
        {
            mux::runtime::validate_group<Media::TransformGroup, Media::TransformCollection>(next, get_strong().as<Media::TransformCollection>(), nullptr);
        };
    }
#else
#include "Media.TransformCollection.factory.g.inl"
#endif

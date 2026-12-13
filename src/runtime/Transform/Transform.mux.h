// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Transform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct Transform : generated::TransformT<Transform>
    {
        using Affine = mux::runtime::Affine;
        virtual Affine matrix() { return Affine::Identity(); }
        static Media::MatrixTransform project(Affine const&);
        Media::GeneralTransform InverseCore() override;
        bool TryTransformCore(Point const&, Point&) override;
    };
}

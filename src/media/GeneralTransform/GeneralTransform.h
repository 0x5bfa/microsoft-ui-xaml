// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.GeneralTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct GeneralTransform : generated::GeneralTransformT<GeneralTransform>
    {
        using Point = winrt::Windows::Foundation::Point;
        using Rect = winrt::Windows::Foundation::Rect;
        Media::GeneralTransform Inverse();
        bool TryTransform(Point const& inPoint, Point& outPoint);
        Point TransformPoint(Point const& value);
        Rect TransformBounds(Rect const& value);
        virtual Media::GeneralTransform InverseCore();
        virtual bool TryTransformCore(Point const& value, Point& result);
        virtual Rect TransformBoundsCore(Rect const& value);
    };
}

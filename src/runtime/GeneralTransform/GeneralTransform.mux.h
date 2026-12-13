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
        Media::GeneralTransform Inverse() { return overridable().InverseCore(); }
        bool TryTransform(Point const& inPoint, Point& outPoint) { return overridable().TryTransformCore(inPoint, outPoint); }
        Point TransformPoint(Point const& value)
        {
            Point output;
            if (!TryTransform(value, output)) throw hresult_invalid_argument();
            return output;
        }
        Rect TransformBounds(Rect const& value) { return overridable().TransformBoundsCore(value); }
        virtual Media::GeneralTransform InverseCore() { return nullptr; }
        virtual bool TryTransformCore(Point const& value, Point& result)
        {
            result = value;
            return true;
        }
        virtual Rect TransformBoundsCore(Rect const& value)
        {
            auto a = TransformPoint({ value.X, value.Y });
            auto b = TransformPoint({ value.X + value.Width, value.Y });
            auto c = TransformPoint({ value.X, value.Y + value.Height });
            auto d = TransformPoint({ value.X + value.Width, value.Y + value.Height });
            auto left = std::min({ a.X, b.X, c.X, d.X });
            auto top = std::min({ a.Y, b.Y, c.Y, d.Y });
            return { left, top, std::max({ a.X, b.X, c.X, d.X }) - left, std::max({ a.Y, b.Y, c.Y, d.Y }) - top };
        }
    };
}

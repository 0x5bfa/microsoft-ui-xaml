// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.GeneralTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Media::GeneralTransform GeneralTransform::Inverse() { return overridable().InverseCore(); }

    bool GeneralTransform::TryTransform(Point const& inPoint, Point& outPoint) { return overridable().TryTransformCore(inPoint, outPoint); }

    GeneralTransform::Point GeneralTransform::TransformPoint(Point const& value)
    {
            Point output;
            if (!TryTransform(value, output)) throw hresult_invalid_argument();
            return output;
        }

    GeneralTransform::Rect GeneralTransform::TransformBounds(Rect const& value) { return overridable().TransformBoundsCore(value); }

    Media::GeneralTransform GeneralTransform::InverseCore() { return nullptr; }

    bool GeneralTransform::TryTransformCore(Point const& value, Point& result)
    {
            result = value;
            return true;
        }

    GeneralTransform::Rect GeneralTransform::TransformBoundsCore(Rect const& value)
    {
            auto a = TransformPoint({ value.X, value.Y });
            auto b = TransformPoint({ value.X + value.Width, value.Y });
            auto c = TransformPoint({ value.X, value.Y + value.Height });
            auto d = TransformPoint({ value.X + value.Width, value.Y + value.Height });
            auto left = std::min({ a.X, b.X, c.X, d.X });
            auto top = std::min({ a.Y, b.Y, c.Y, d.Y });
            return { left, top, std::max({ a.X, b.X, c.X, d.X }) - left, std::max({ a.Y, b.Y, c.Y, d.Y }) - top };
        }
}

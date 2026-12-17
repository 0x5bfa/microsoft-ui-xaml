// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "RectHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct RectHelper : RectHelperT<RectHelper>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        using Size = winrt::Windows::Foundation::Size;
        using Point = winrt::Windows::Foundation::Point;
        static Rect Empty();
        static Rect FromCoordinatesAndDimensions(float x, float y, float width, float height);
        static Rect FromPoints(Point a, Point b);
        static Rect FromLocationAndSize(Point location, Size size);
        static bool GetIsEmpty(Rect r);
        static float GetLeft(Rect r);
        static float GetTop(Rect r);
        static float GetRight(Rect r);
        static float GetBottom(Rect r);
        static bool Contains(Rect r, Point p);
        static bool Equals(Rect a, Rect b);
        static Rect Intersect(Rect a, Rect b);
        static Rect Union(Rect r, Point p);
        static Rect Union(Rect a, Rect b);
    };
}

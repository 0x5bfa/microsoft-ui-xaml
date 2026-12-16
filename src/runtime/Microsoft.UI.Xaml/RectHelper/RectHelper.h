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
        static Rect Empty() { return { INFINITY, INFINITY, -INFINITY, -INFINITY }; }
        static Rect FromCoordinatesAndDimensions(float x, float y, float width, float height)
        {
            if (width < 0 || height < 0) throw hresult_invalid_argument();
            return { x, y, width, height };
        }
        static Rect FromPoints(Point a, Point b)
        {
            return { std::min(a.X, b.X), std::min(a.Y, b.Y), std::abs(a.X - b.X), std::abs(a.Y - b.Y) };
        }
        static Rect FromLocationAndSize(Point location, Size size)
        {
            if (size.Width < 0 || size.Height < 0) return Empty();
            return { location.X, location.Y, size.Width, size.Height };
        }
        static bool GetIsEmpty(Rect r) { return r.Width < 0; }
        static float GetLeft(Rect r) { return r.X; }
        static float GetTop(Rect r) { return r.Y; }
        static float GetRight(Rect r) { return GetIsEmpty(r) ? -INFINITY : r.X + r.Width; }
        static float GetBottom(Rect r) { return GetIsEmpty(r) ? -INFINITY : r.Y + r.Height; }
        static bool Contains(Rect r, Point p)
        {
            return p.X >= r.X && p.X - r.Width <= r.X && p.Y >= r.Y && p.Y - r.Height <= r.Y;
        }
        static bool Equals(Rect a, Rect b) { return GetIsEmpty(a) ? GetIsEmpty(b) : a == b; }
        static Rect Intersect(Rect a, Rect b)
        {
            if (GetIsEmpty(a) || GetIsEmpty(b)) return Empty();
            auto x = std::max(a.X, b.X), y = std::max(a.Y, b.Y);
            auto right = std::min(GetRight(a), GetRight(b)), bottom = std::min(GetBottom(a), GetBottom(b));
            if (x > right || y > bottom) return Empty();
            return { x, y, right - x, bottom - y };
        }
        static Rect Union(Rect r, Point p) { return Union(r, Rect{ p.X, p.Y, 0, 0 }); }
        static Rect Union(Rect a, Rect b)
        {
            if (GetIsEmpty(a)) return b;
            if (GetIsEmpty(b)) return a;
            auto x = std::min(a.X, b.X), y = std::min(a.Y, b.Y);
            auto width = a.Width == INFINITY || b.Width == INFINITY ? INFINITY : std::max(GetRight(a), GetRight(b)) - x;
            auto height = a.Height == INFINITY || b.Height == INFINITY ? INFINITY : std::max(GetBottom(a), GetBottom(b)) - y;
            return { x, y, width, height };
        }
    };
}

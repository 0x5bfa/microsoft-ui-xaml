// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <cassert>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    enum class ScrollOrientation
    {
        Vertical,
        Horizontal
    };

    class OrientationBasedMeasures
    {
    public:
        ScrollOrientation GetScrollOrientation() const { return m_orientation; }
        void SetScrollOrientation(ScrollOrientation value) { m_orientation = value; }

        // Major - Scrolling/virtualizing direction
        // Minor - Opposite direction
        float& Major(const winrt::Windows::Foundation::Size& size);
        float& Minor(const winrt::Windows::Foundation::Size& size);
        float& Major(const winrt::Windows::Foundation::Point& point);
        float& Minor(const winrt::Windows::Foundation::Point& point);

        float& MajorSize(const winrt::Windows::Foundation::Rect& rect);
        float& MinorSize(const winrt::Windows::Foundation::Rect& rect);
        float& MajorStart(const winrt::Windows::Foundation::Rect& rect);
        float MajorEnd(const winrt::Windows::Foundation::Rect& rect) const;
        float& MinorStart(const winrt::Windows::Foundation::Rect& rect);
        float MinorEnd(const winrt::Windows::Foundation::Rect& rect) const;

        winrt::Windows::Foundation::Rect MinorMajorRect(float minor, float major, float minorSize, float majorSize);
        winrt::Windows::Foundation::Point MinorMajorPoint(float minor, float major);
        winrt::Windows::Foundation::Size MinorMajorSize(float minor, float major);

    private:
        ScrollOrientation m_orientation { ScrollOrientation::Vertical };
    };
}

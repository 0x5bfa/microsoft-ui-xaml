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
        float Major(winrt::Windows::Foundation::Size const& size) const;
        float Minor(winrt::Windows::Foundation::Size const& size) const;
        float Major(winrt::Windows::Foundation::Point const& point) const;
        float Minor(winrt::Windows::Foundation::Point const& point) const;

        float MajorSize(winrt::Windows::Foundation::Rect const& rect) const;
        float& MajorSize(winrt::Windows::Foundation::Rect& rect) const;
        float MinorSize(winrt::Windows::Foundation::Rect const& rect) const;
        float& MinorSize(winrt::Windows::Foundation::Rect& rect) const;
        float MajorStart(winrt::Windows::Foundation::Rect const& rect) const;
        float& MajorStart(winrt::Windows::Foundation::Rect& rect) const;
        float MajorEnd(const winrt::Windows::Foundation::Rect& rect) const;
        float MinorStart(winrt::Windows::Foundation::Rect const& rect) const;
        float& MinorStart(winrt::Windows::Foundation::Rect& rect) const;
        float MinorEnd(const winrt::Windows::Foundation::Rect& rect) const;

        winrt::Windows::Foundation::Rect MinorMajorRect(float minor, float major, float minorSize, float majorSize);
        winrt::Windows::Foundation::Point MinorMajorPoint(float minor, float major);
        winrt::Windows::Foundation::Size MinorMajorSize(float minor, float major);

    private:
        ScrollOrientation m_orientation { ScrollOrientation::Vertical };
    };
}

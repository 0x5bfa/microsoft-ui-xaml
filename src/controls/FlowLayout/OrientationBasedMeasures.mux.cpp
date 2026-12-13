// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/FlowLayout/FlowLayout.mux.h"
#include "OrientationBasedMeasures.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    float& OrientationBasedMeasures::Major(const winrt::Windows::Foundation::Size &size)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Size&)size).Height : ((winrt::Windows::Foundation::Size&)size).Width;
    }

    float& OrientationBasedMeasures::Minor(const winrt::Windows::Foundation::Size& size)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Size&)size).Width : ((winrt::Windows::Foundation::Size&)size).Height;
    }

    float& OrientationBasedMeasures::Major(const winrt::Windows::Foundation::Point& point)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Point&)point).Y : ((winrt::Windows::Foundation::Point&)point).X;
    }

    float& OrientationBasedMeasures::Minor(const winrt::Windows::Foundation::Point& point)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Point&)point).X : ((winrt::Windows::Foundation::Point&)point).Y;
    }

    float& OrientationBasedMeasures::MajorSize(const winrt::Windows::Foundation::Rect& rect)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Rect&)rect).Height : ((winrt::Windows::Foundation::Rect&)rect).Width;
    }

    float& OrientationBasedMeasures::MinorSize(const winrt::Windows::Foundation::Rect& rect)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Rect&)rect).Width : ((winrt::Windows::Foundation::Rect&)rect).Height;
    }

    float& OrientationBasedMeasures::MajorStart(const winrt::Windows::Foundation::Rect& rect)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Rect&)rect).Y : ((winrt::Windows::Foundation::Rect&)rect).X;
    }

    float OrientationBasedMeasures::MajorEnd(const winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ?
            rect.Y + rect.Height : rect.X + rect.Width;
    }

    float& OrientationBasedMeasures::MinorStart(const winrt::Windows::Foundation::Rect& rect)
    {
        return m_orientation == ScrollOrientation::Vertical ? ((winrt::Windows::Foundation::Rect&)rect).X : ((winrt::Windows::Foundation::Rect&)rect).Y;
    }

    float OrientationBasedMeasures::MinorEnd(const winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ?
            rect.X + rect.Width : rect.Y + rect.Height;
    }

    winrt::Windows::Foundation::Rect OrientationBasedMeasures::MinorMajorRect(float minor, float major, float minorSize, float majorSize)
    {
        return m_orientation == ScrollOrientation::Vertical ?
            winrt::Windows::Foundation::Rect{ minor, major, minorSize, majorSize } :
            winrt::Windows::Foundation::Rect{ major, minor, majorSize, minorSize };
    }

    winrt::Windows::Foundation::Point OrientationBasedMeasures::MinorMajorPoint(float minor, float major)
    {
        return m_orientation == ScrollOrientation::Vertical ?
            winrt::Windows::Foundation::Point(minor, major) :
            winrt::Windows::Foundation::Point(major, minor);
    }

    winrt::Windows::Foundation::Size OrientationBasedMeasures::MinorMajorSize(float minor, float major)
    {
        return m_orientation == ScrollOrientation::Vertical ?
            winrt::Windows::Foundation::Size(minor, major) :
            winrt::Windows::Foundation::Size(major, minor);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/FlowLayout/FlowLayout.mux.h"
#include "OrientationBasedMeasures.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    float OrientationBasedMeasures::Major(winrt::Windows::Foundation::Size const& size) const
    {
        return m_orientation == ScrollOrientation::Vertical ? size.Height : size.Width;
    }

    float OrientationBasedMeasures::Minor(winrt::Windows::Foundation::Size const& size) const
    {
        return m_orientation == ScrollOrientation::Vertical ? size.Width : size.Height;
    }

    float OrientationBasedMeasures::Major(winrt::Windows::Foundation::Point const& point) const
    {
        return m_orientation == ScrollOrientation::Vertical ? point.Y : point.X;
    }

    float OrientationBasedMeasures::Minor(winrt::Windows::Foundation::Point const& point) const
    {
        return m_orientation == ScrollOrientation::Vertical ? point.X : point.Y;
    }

    float OrientationBasedMeasures::MajorSize(winrt::Windows::Foundation::Rect const& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.Height : rect.Width;
    }

    float& OrientationBasedMeasures::MajorSize(winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.Height : rect.Width;
    }

    float OrientationBasedMeasures::MinorSize(winrt::Windows::Foundation::Rect const& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.Width : rect.Height;
    }

    float& OrientationBasedMeasures::MinorSize(winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.Width : rect.Height;
    }

    float OrientationBasedMeasures::MajorStart(winrt::Windows::Foundation::Rect const& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.Y : rect.X;
    }

    float& OrientationBasedMeasures::MajorStart(winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.Y : rect.X;
    }

    float OrientationBasedMeasures::MajorEnd(const winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ?
            rect.Y + rect.Height : rect.X + rect.Width;
    }

    float OrientationBasedMeasures::MinorStart(winrt::Windows::Foundation::Rect const& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.X : rect.Y;
    }

    float& OrientationBasedMeasures::MinorStart(winrt::Windows::Foundation::Rect& rect) const
    {
        return m_orientation == ScrollOrientation::Vertical ? rect.X : rect.Y;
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

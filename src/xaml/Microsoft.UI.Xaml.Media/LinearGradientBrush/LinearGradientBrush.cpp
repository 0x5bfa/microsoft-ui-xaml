// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_BRUSHANIMATION)
    comp::CompositionLinearGradientBrush LinearGradientBrush::animation_source()
    {
        tracking.check_thread();
        if (!backing)
        {
            backing = Media::CompositionTarget::GetCompositorForCurrentThread().CreateLinearGradientBrush();
            backing.Offset(Translation());
            backing.RotationAngleInDegrees(float(Rotation()));
            backing.Scale(Scale());
            backing.CenterPoint(CenterPoint());
            backing.TransformMatrix(TransformMatrix());
            invalidated(false);
        }
        return backing;
    }
#else
#include "Media.LinearGradientBrush.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    winrt::Windows::Foundation::Point LinearGradientBrush::DefaultEndPoint() { return { 1, 1 }; }

    LinearGradientBrush::LinearGradientBrush(Media::GradientStopCollection const& stops, double angle)
    {
            auto radians = float(angle * 3.141592653589793 / 180.);
            GradientStops(stops);
            EndPoint({ std::cos(radians), std::sin(radians) });
        }

    LinearGradientBrush::float2 LinearGradientBrush::Translation() const { return m_Translation; }

    void LinearGradientBrush::Translation(float2 const& value)
    {
            if (m_Translation == value) return;
            m_Translation = value;
            if (backing) backing.Offset(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.TranslationChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }

    double LinearGradientBrush::Rotation() const { return m_Rotation; }

    void LinearGradientBrush::Rotation(double const& value)
    {
            if (m_Rotation == value) return;
            m_Rotation = value;
            if (backing) backing.RotationAngleInDegrees(float(value));
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.RotationChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }

    LinearGradientBrush::float2 LinearGradientBrush::Scale() const { return m_Scale; }

    void LinearGradientBrush::Scale(float2 const& value)
    {
            if (m_Scale == value) return;
            m_Scale = value;
            if (backing) backing.Scale(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.ScaleChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }

    LinearGradientBrush::float3x2 LinearGradientBrush::TransformMatrix() const { return m_TransformMatrix; }

    void LinearGradientBrush::TransformMatrix(float3x2 const& value)
    {
            if (m_TransformMatrix == value) return;
            m_TransformMatrix = value;
            if (backing) backing.TransformMatrix(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.TransformMatrixChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }

    LinearGradientBrush::float2 LinearGradientBrush::CenterPoint() const { return m_CenterPoint; }

    void LinearGradientBrush::CenterPoint(float2 const& value)
    {
            if (m_CenterPoint == value) return;
            m_CenterPoint = value;
            if (backing) backing.CenterPoint(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.CenterPointChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }
}
#endif

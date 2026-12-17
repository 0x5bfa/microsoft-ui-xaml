// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.LinearGradientBrush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct LinearGradientBrush : generated::LinearGradientBrushT<LinearGradientBrush>
    {
        using float2 = winrt::Windows::Foundation::Numerics::float2;
        using float3x2 = winrt::Windows::Foundation::Numerics::float3x2;
        static winrt::Windows::Foundation::Point DefaultEndPoint() { return { 1, 1 }; }

        LinearGradientBrush() = default;
        LinearGradientBrush(Media::GradientStopCollection const& stops, double angle)
        {
            auto radians = float(angle * 3.141592653589793 / 180.);
            GradientStops(stops);
            EndPoint({ std::cos(radians), std::sin(radians) });
        }

        UI::Composition::CompositionLinearGradientBrush animation_source();
        UI::Composition::CompositionLinearGradientBrush backing{ nullptr };

        float2 Translation() const { return m_Translation; }
        void Translation(float2 const& value)
        {
            if (m_Translation == value) return;
            m_Translation = value;
            if (backing) backing.Offset(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.TranslationChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }
        float2 m_Translation{};
        double Rotation() const { return m_Rotation; }
        void Rotation(double const& value)
        {
            if (m_Rotation == value) return;
            m_Rotation = value;
            if (backing) backing.RotationAngleInDegrees(float(value));
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.RotationChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }
        double m_Rotation{};
        float2 Scale() const { return m_Scale; }
        void Scale(float2 const& value)
        {
            if (m_Scale == value) return;
            m_Scale = value;
            if (backing) backing.Scale(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.ScaleChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }
        float2 m_Scale{ 1, 1 };
        float3x2 TransformMatrix() const { return m_TransformMatrix; }
        void TransformMatrix(float3x2 const& value)
        {
            if (m_TransformMatrix == value) return;
            m_TransformMatrix = value;
            if (backing) backing.TransformMatrix(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.TransformMatrixChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }
        float3x2 m_TransformMatrix{ 1, 0, 0, 1, 0, 0 };
        float2 CenterPoint() const { return m_CenterPoint; }
        void CenterPoint(float2 const& value)
        {
            if (m_CenterPoint == value) return;
            m_CenterPoint = value;
            if (backing) backing.CenterPoint(value);
            invalidated(false);
            raise<winrt::Windows::Foundation::TypedEventHandler<Media::LinearGradientBrush, Object>>(
                L"Microsoft.UI.Xaml.Media.LinearGradientBrush.CenterPointChanged", get_strong().as<Media::LinearGradientBrush>(), Object{ nullptr });
        }
        float2 m_CenterPoint{};
    };
}

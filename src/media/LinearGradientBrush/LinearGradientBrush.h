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
        static winrt::Windows::Foundation::Point DefaultEndPoint();

        LinearGradientBrush() = default;
        LinearGradientBrush(Media::GradientStopCollection const& stops, double angle);

        UI::Composition::CompositionLinearGradientBrush animation_source();
        UI::Composition::CompositionLinearGradientBrush backing{ nullptr };

        float2 Translation() const;
        void Translation(float2 const& value);
        float2 m_Translation{};
        double Rotation() const;
        void Rotation(double const& value);
        double m_Rotation{};
        float2 Scale() const;
        void Scale(float2 const& value);
        float2 m_Scale{ 1, 1 };
        float3x2 TransformMatrix() const;
        void TransformMatrix(float3x2 const& value);
        float3x2 m_TransformMatrix{ 1, 0, 0, 1, 0, 0 };
        float2 CenterPoint() const;
        void CenterPoint(float2 const& value);
        float2 m_CenterPoint{};
    };
}

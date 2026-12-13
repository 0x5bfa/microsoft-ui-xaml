// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    UI::Composition::Visual UIElement::GetVisualInternal()
    {
        tracking.check_thread();
        if (!compositionVisual)
        {
            auto owner = host();
            auto compositor = owner && owner->composition ? owner->composition.Compositor() :
                Hosting::implementation::WindowsXamlManager::current().compositor;
            compositionVisual = compositor.CreateContainerVisual();
            sync_visual();
        }
        return compositionVisual;
    }

    void UIElement::sync_visual()
    {
        if (!compositionVisual) return;
        auto& v = compositionVisual;
        auto offset = ActualOffset() + Translation();
        if (v.Offset() != offset) v.Offset(offset);
        if (v.Size() != ActualSize()) v.Size(ActualSize());
        if (v.Opacity() != float(Opacity())) v.Opacity(float(Opacity()));
        auto scale = Scale();
        scale.x *= layoutScale;
        scale.y *= layoutScale;
        if (v.Scale() != scale) v.Scale(scale);
        if (auto clip = local_clip())
        {
            auto inset = v.Clip().try_as<UI::Composition::InsetClip>();
            if (!inset) inset = v.Compositor().CreateInsetClip();
            inset.LeftInset(clip->X);
            inset.TopInset(clip->Y);
            inset.RightInset(bounds.Width - clip->X - clip->Width);
            inset.BottomInset(bounds.Height - clip->Y - clip->Height);
            if (!v.Clip()) v.Clip(inset);
        }
        else if (v.Clip()) v.Clip(nullptr);
        if (v.CenterPoint() != CenterPoint()) v.CenterPoint(CenterPoint());
        if (v.RotationAxis() != RotationAxis()) v.RotationAxis(RotationAxis());
        if (v.RotationAngleInDegrees() != Rotation()) v.RotationAngleInDegrees(Rotation());
        auto matrix = TransformMatrix();
        if (RenderTransform())
        {
            auto m = render_transform();
            matrix = Matrix{ m._11, m._12, 0, 0, m._21, m._22, 0, 0,
                0, 0, 1, 0, m._31, m._32, 0, 1 } * matrix;
        }
        if (v.TransformMatrix() != matrix) v.TransformMatrix(matrix);
    }

    void UIElement::visual_changed(std::wstring_view name)
    {
        InvalidateMeasure();
        sync_visual();
        raise<winrt::Windows::Foundation::TypedEventHandler<Visual, Object>>(name, self(), Object{ nullptr });
    }

    static hstring target(hstring const& name)
    {
        if (name == L"Translation") return L"Offset";
        if (name == L"Rotation") return L"RotationAngleInDegrees";
        return name;
    }

    void UIElement::StartAnimation(Animation const& value)
    {
        if (!value) throw hresult_invalid_argument();
        if (auto animation = value.try_as<UI::Composition::CompositionAnimation>())
            GetVisualInternal().StartAnimation(target(animation.Target()), animation);
        else GetVisualInternal().StartAnimationGroup(value);
    }

    void UIElement::StopAnimation(Animation const& value)
    {
        if (!value) throw hresult_invalid_argument();
        if (auto animation = value.try_as<UI::Composition::CompositionAnimation>())
            GetVisualInternal().StopAnimation(target(animation.Target()));
        else GetVisualInternal().StopAnimationGroup(value);
    }

    void UIElement::PopulatePropertyInfo(hstring const& name, Info const& info)
    {
        overridable().PopulatePropertyInfoOverride(name, info);
    }

    void UIElement::PopulatePropertyInfoOverride(hstring const& name, Info const& info)
    {
        if (!info) throw hresult_invalid_argument();
        GetVisualInternal().as<UI::Composition::IAnimationObject>().PopulatePropertyInfo(target(name), info);
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/PlaneProjection/ProjectionMatrix.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Internal/LayoutTransitionElementUtilities/Transitions.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/winrt/Host.h"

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

    namespace
    {
        namespace comp = winrt::Microsoft::UI::Composition;
        using Span = winrt::Windows::Foundation::TimeSpan;
        using Vector = winrt::Windows::Foundation::Numerics::float3;
        using Visual = comp::Visual;

        template<class T>
        void animate(Visual const& visual, hstring const& name, T from, T to, Span duration)
        {
            if (duration.count() <= 0 || from == to) return;
            auto compositor = visual.Compositor();
            auto curve = [&]
            {
                if constexpr (std::is_same_v<T, float>) return compositor.CreateScalarKeyFrameAnimation();
                else return compositor.CreateVector3KeyFrameAnimation();
            }();
            curve.Duration(duration);
            curve.InsertKeyFrame(0, from);
            curve.InsertKeyFrame(1, to, compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1 }));
            visual.StartAnimation(name, curve);
        }

        void vector_transition(Visual const& visual, hstring const& name, Vector from, Vector to,
            Xaml::Vector3Transition const& policy)
        {
            using Mask = Xaml::Vector3TransitionComponents;
            auto mask = policy.Components();
            if ((mask & Mask::X) != Mask::X) from.x = to.x;
            if ((mask & Mask::Y) != Mask::Y) from.y = to.y;
            if ((mask & Mask::Z) != Mask::Z) from.z = to.z;
            animate(visual, name, from, to, policy.Duration());
        }

    }

    void UIElement::sync_visual(bool presenting)
    {
        if (!compositionVisual) return;
        auto& v = compositionVisual;
        auto offset = ActualOffset() + Translation();
        if (compositionState && compositionState->translating)
            v.Properties().InsertVector3(L"LayoutOffset", offset);
        else if (auto old = v.Offset(); old != offset)
        {
            v.Offset(offset);
            if (presented && translationTransition && bounds.X == presented->X && bounds.Y == presented->Y)
                vector_transition(v, L"Offset", old, offset, translationTransition);
        }
        if (v.Size() != ActualSize()) v.Size(ActualSize());
        if (auto old = v.Opacity(); old != float(Opacity()))
        {
            v.Opacity(float(Opacity()));
            if (presented && opacityTransition) animate(v, L"Opacity", old, float(Opacity()), opacityTransition.Duration());
        }
        auto scale = Scale();
        scale.x *= layoutScale;
        scale.y *= layoutScale;
        if (auto old = v.Scale(); old != scale)
        {
            v.Scale(scale);
            if (presented && scaleTransition) vector_transition(v, L"Scale", old, scale, scaleTransition);
        }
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
        if (auto old = v.RotationAngleInDegrees(); old != Rotation())
        {
            v.RotationAngleInDegrees(Rotation());
            if (presented && rotationTransition) animate(v, L"RotationAngleInDegrees", old, Rotation(), rotationTransition.Duration());
        }
        auto matrix = mux::runtime::element_matrix(self(), bounds.Width, bounds.Height);
        if (RenderTransform())
        {
            auto m = render_transform();
            matrix = Matrix{ m._11, m._12, 0, 0, m._21, m._22, 0, 0,
                0, 0, 1, 0, m._31, m._32, 0, 1 } * matrix;
        }
        if (v.TransformMatrix() != matrix) v.TransformMatrix(matrix);
        if (presenting && (!presented || presented->X != bounds.X || presented->Y != bounds.Y))
        {
            mux::runtime::transitions::present(*this);
            presented = bounds;
        }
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

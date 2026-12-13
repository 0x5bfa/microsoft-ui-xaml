// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UIElement.mux.g.h"
#include "runtime/WinRT/Host.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct UIElement : generated::UIElementT<UIElement>
    {
        using Visual = mux::runtime::Visual;
        using Visuals = mux::runtime::Visuals;
        using Size = mux::runtime::Size;
        using Rect = mux::runtime::Rect;
        using Host = mux::runtime::Host;
        using Surface = mux::runtime::Surface;
        using Peer = Automation::Peers::AutomationPeer;
        using PointerAction = mux::runtime::PointerAction;
        Visual self() { return get_strong().as<Visual>(); }
        static UIElement& node(Visual const& value) { return *get_self<UIElement>(value); }
        virtual Visuals children() { return {}; }
        virtual void context_changed() {}
        virtual void loaded(bool) {}
        virtual void prepare() {}
        virtual void paint(Surface&, Rect const&, double) {}
        virtual Size measure_core(Size size) { return {}; }
        virtual void arrange_core(Rect const&) {}
        virtual void on_key(Input::KeyRoutedEventArgs const&, bool, bool) {}
        virtual void on_pointer(Input::PointerRoutedEventArgs const&, PointerAction) {}
        virtual void on_focus(Xaml::RoutedEventArgs const&, bool) {}
        Peer create_peer() { return overridable().OnCreateAutomationPeer(); }
        virtual Peer OnCreateAutomationPeer() { return nullptr; }
        virtual bool enabled() { return true; }
        virtual void invoke() {}
        static double DefaultOpacity() { return 1; }
        static bool DefaultIsHitTestVisible() { return true; }
        static bool DefaultIsTapEnabled() { return true; }
        ~UIElement();
        void replaced(Property const&, Object const&, Object const&) override;
        struct BrushSubscription
        {
            weak_ref<Media::Brush> brush;
            int64_t opacity{}, color{};
            void disconnect() noexcept;
        };
        std::map<Property const*, BrushSubscription> brushes;
        void changed(Property const&) override;
        void validate_child(Visual const&);
        void adopt(Visual const&);
        void orphan(Visual const&);
        void connect(Xaml::XamlRoot const&);
        void Measure(Size const&);
        void Arrange(Rect const&);
        void InvalidateMeasure();
        void InvalidateArrange() { InvalidateMeasure(); }
        void UpdateLayout();
        Size DesiredSize() { return desired; }
        Size RenderSize() { return { bounds.Width, bounds.Height }; }
        winrt::Windows::Foundation::Numerics::float3 ActualOffset() { return { bounds.X, bounds.Y, 0 }; }
        winrt::Windows::Foundation::Numerics::float2 ActualSize() { return { bounds.Width, bounds.Height }; }
        Xaml::XamlRoot XamlRoot() { return root.get(); }
        void XamlRoot(Xaml::XamlRoot const& value);
        double RasterizationScale();
        void RasterizationScale(double value);
        Host* host();
        Rect absolute();
        void draw(Surface&, double);
        Visual hit(float x, float y);
        using Vector = winrt::Windows::Foundation::Numerics::float3;
        using Matrix = winrt::Windows::Foundation::Numerics::float4x4;
        using Animation = UI::Composition::ICompositionAnimationBase;
        using Info = UI::Composition::AnimationPropertyInfo;
        UI::Composition::Visual GetVisualInternal();
        void StartAnimation(Animation const&);
        void StopAnimation(Animation const&);
        void PopulatePropertyInfoOverride(hstring const&, Info const&);
        void PopulatePropertyInfo(hstring const&, Info const&);
        void sync_visual();
        void visual_changed(std::wstring_view);
        mux::runtime::Container compositionVisual{ nullptr };
        Vector translation{};
        Vector Translation() { return translation; }
        void Translation(Vector const& value)
        {
            if (translation == value) return;
            translation = value;
            visual_changed(L"Microsoft.UI.Xaml.UIElement.TranslationChanged");
        }
        float rotation{};
        float Rotation() { return rotation; }
        void Rotation(float value)
        {
            if (rotation == value) return;
            rotation = value;
            visual_changed(L"Microsoft.UI.Xaml.UIElement.RotationChanged");
        }
        Vector scale{ 1, 1, 1 };
        Vector Scale() { return scale; }
        void Scale(Vector const& value)
        {
            if (scale == value) return;
            scale = value;
            visual_changed(L"Microsoft.UI.Xaml.UIElement.ScaleChanged");
        }
        Vector rotationAxis{ 0, 0, 1 };
        Vector RotationAxis() { return rotationAxis; }
        void RotationAxis(Vector const& value)
        {
            if (rotationAxis == value) return;
            rotationAxis = value;
            visual_changed(L"Microsoft.UI.Xaml.UIElement.RotationAxisChanged");
        }
        Vector centerPoint{};
        Vector CenterPoint() { return centerPoint; }
        void CenterPoint(Vector const& value)
        {
            if (centerPoint == value) return;
            centerPoint = value;
            visual_changed(L"Microsoft.UI.Xaml.UIElement.CenterPointChanged");
        }
        Matrix transformMatrix{ Matrix::identity() };
        Matrix TransformMatrix() { return transformMatrix; }
        void TransformMatrix(Matrix const& value)
        {
            if (transformMatrix == value) return;
            transformMatrix = value;
            visual_changed(L"Microsoft.UI.Xaml.UIElement.TransformMatrixChanged");
        }
        Xaml::ScalarTransition opacityTransition{ nullptr };
        Xaml::ScalarTransition OpacityTransition() { return opacityTransition; }
        void OpacityTransition(Xaml::ScalarTransition const& value) { opacityTransition = value; }
        Xaml::ScalarTransition rotationTransition{ nullptr };
        Xaml::ScalarTransition RotationTransition() { return rotationTransition; }
        void RotationTransition(Xaml::ScalarTransition const& value) { rotationTransition = value; }
        Xaml::Vector3Transition translationTransition{ nullptr };
        Xaml::Vector3Transition TranslationTransition() { return translationTransition; }
        void TranslationTransition(Xaml::Vector3Transition const& value) { translationTransition = value; }
        Xaml::Vector3Transition scaleTransition{ nullptr };
        Xaml::Vector3Transition ScaleTransition() { return scaleTransition; }
        void ScaleTransition(Xaml::Vector3Transition const& value) { scaleTransition = value; }
        bool Focus(Xaml::FocusState const& state);
        void set_focus(Xaml::FocusState state);
        bool CapturePointer(Input::Pointer const&);
        void ReleasePointerCapture(Input::Pointer const&);
        void ReleasePointerCaptures();
        virtual void on_tapped(Input::TappedRoutedEventArgs const&) {}
        void dispatch_key(Input::KeyRoutedEventArgs const&, bool down, bool preview);
        void dispatch_pointer(Input::PointerRoutedEventArgs const&, PointerAction);
        static Xaml::RoutedEvent event_id(std::wstring_view);
        static Xaml::RoutedEvent KeyDownEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.KeyDown"); }
        static Xaml::RoutedEvent KeyUpEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.KeyUp"); }
        static Xaml::RoutedEvent PreviewKeyDownEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PreviewKeyDown"); }
        static Xaml::RoutedEvent PreviewKeyUpEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PreviewKeyUp"); }
        static Xaml::RoutedEvent PointerPressedEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerPressed"); }
        static Xaml::RoutedEvent PointerReleasedEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerReleased"); }
        static Xaml::RoutedEvent PointerEnteredEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerEntered"); }
        static Xaml::RoutedEvent PointerExitedEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerExited"); }
        static Xaml::RoutedEvent PointerMovedEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerMoved"); }
        static Xaml::RoutedEvent PointerCanceledEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerCanceled"); }
        static Xaml::RoutedEvent PointerCaptureLostEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.PointerCaptureLost"); }
        static Xaml::RoutedEvent TappedEvent() { return event_id(L"Microsoft.UI.Xaml.UIElement.Tapped"); }
        void AddHandler(Xaml::RoutedEvent const&, Object const&, bool);
        void RemoveHandler(Xaml::RoutedEvent const&, Object const&);

        weak_ref<Visual> parent;
        weak_ref<Xaml::XamlRoot> root;
        mux::runtime::tracker_ref<Peer> peer{ tracking };
        Rect bounds{};
        Size desired{};
        bool measuring{}, arranging{};
        std::map<int64_t, std::pair<std::wstring_view, void*>> handlers;
    };
}

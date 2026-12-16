// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UIElement.mux.g.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/Manipulation.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/CompositionState.h"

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
        float layoutScale{ 1 };
        std::optional<Rect> local_clip();
        virtual Visuals children() { return {}; }
        virtual void context_changed() {}
        virtual void changing_root(bool) {}
        virtual void loaded(bool, bool) {}
        virtual void prepare() {}
        virtual void paint(Surface&, Rect const&, double) {}
        virtual Size measure_core(Size size) { return {}; }
        virtual void arrange_core(Rect const&) {}
        Peer create_peer() { return overridable().OnCreateAutomationPeer(); }
        virtual Peer OnCreateAutomationPeer() { return nullptr; }
        virtual bool enabled() { return true; }
        virtual void invoke() {}
        static auto DefaultManipulationMode() { return Input::ManipulationModes::System; }
        static double DefaultOpacity() { return 1; }
        static bool DefaultIsHitTestVisible() { return true; }
        static bool DefaultIsTapEnabled() { return true; }
        static bool DefaultIsDoubleTapEnabled() { return true; }
        static bool DefaultIsRightTapEnabled() { return true; }
        static bool DefaultIsHoldingEnabled() { return true; }
        ~UIElement();
        void replaced(Property const&, Object const&, Object const&) override;
        using LightVector = winrt::Windows::Foundation::Collections::IVector<Media::XamlLight>;
        std::unique_ptr<mux::runtime::tracker_ref<LightVector>> lightList;
        std::set<hstring> lightTargets;
        Object initial(Property const&) override;
        void connect_lights(bool);
        void apply_lights();
        struct BrushSubscription;
        std::map<Property const*, std::shared_ptr<BrushSubscription>> brushes;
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
        winrt::Windows::Foundation::Numerics::float2 ActualSize();
        Xaml::XamlRoot XamlRoot() { return root.get(); }
        void XamlRoot(Xaml::XamlRoot const& value);
        double RasterizationScale();
        void RasterizationScale(double value);
        Host* host();
        Visuals stacking_order();
        mux::runtime::Affine render_transform();
        mux::runtime::Affine world_transform();
        Media::GeneralTransform try_inverse_world_transform();
        Media::GeneralTransform TransformToVisual(Visual const&);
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
        void sync_visual(bool presenting = false);
        std::optional<Rect> presented;
        void visual_changed(std::wstring_view);
        mux::runtime::Container compositionVisual{ nullptr };
        std::shared_ptr<mux::runtime::CompositionState> compositionState;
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
        using InteractionVector = winrt::Windows::Foundation::Collections::IVector<Xaml::InteractionBase>;
        InteractionVector Interactions();
        mux::runtime::tracker_ref<InteractionVector> interactions{ tracking };
        using InteractionList = winrt::Windows::Foundation::Collections::IVectorView<Xaml::InteractionBase>;
        InteractionList interaction_handlers(Xaml::RoutedEvent const&);
        winrt::Windows::Foundation::IAsyncOperation<winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation>
            StartDragAsync(UI::Input::PointerPoint);
        static bool TryStartDirectManipulation(Input::Pointer const&);
        static void RegisterAsScrollPort(Xaml::UIElement const&);
        bool CancelDirectManipulations();
        std::shared_ptr<mux::runtime::ManipulationState> manipulations;
        void StartBringIntoView();
        void StartBringIntoView(Xaml::BringIntoViewOptions const&);
        virtual void OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const&) {}
        virtual void OnDisconnectVisualChildren() {}
        void disconnect_visual_children() { overridable().OnDisconnectVisualChildren(); }
        using Points = winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::Point>;
        virtual winrt::Windows::Foundation::Collections::IIterable<Points> FindSubElementsForTouchTargeting(
            winrt::Windows::Foundation::Point const&, Rect const&) { return nullptr; }
        using TabChildren = winrt::Windows::Foundation::Collections::IIterable<Xaml::DependencyObject>;
        TabChildren GetChildrenInTabFocusOrder();
        TabChildren tab_children() { return overridable().GetChildrenInTabFocusOrder(); }
        static int32_t DefaultTabIndex() { return INT32_MAX; }
        bool Focus(Xaml::FocusState const& state);
        void set_focus(Xaml::FocusState state, bool notify, guid correlation = {});
        void notify_focus(bool gained, guid correlation = {});
        UI::Input::InputCursor ProtectedCursor() { return cursor; }
        void ProtectedCursor(UI::Input::InputCursor const& value);
        UI::Input::InputCursor cursor{ nullptr };
        bool CapturePointer(Input::Pointer const&);
        void ReleasePointerCapture(Input::Pointer const&);
        void ReleasePointerCaptures();
        winrt::Windows::Foundation::Collections::IVector<Input::KeyboardAccelerator> KeyboardAccelerators();
        void TryInvokeKeyboardAccelerator(Input::ProcessKeyboardAcceleratorEventArgs const&);
        virtual void OnKeyboardAcceleratorInvoked(Input::KeyboardAcceleratorInvokedEventArgs const&);
        virtual void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&);
        void dispatch_key(Input::KeyRoutedEventArgs const&, bool down, bool preview);
        void dispatch_pointer(Input::PointerRoutedEventArgs const&, PointerAction);
        void AddHandler(Xaml::RoutedEvent const&, Object const&, bool);
        void RemoveHandler(Xaml::RoutedEvent const&, Object const&);

        // A resource dictionary owns its elements without becoming a visual ancestor.
        weak_ref<Xaml::DependencyObject> association;
        Visual visual_parent() const { return association.get().try_as<Visual>(); }
        weak_ref<Xaml::XamlRoot> root;
        mux::runtime::tracker_ref<Peer> peer{ tracking };
        Rect bounds{}, layoutSlot{};
        Size availableSize{};
        static thread_local weak_ref<Visual> layoutFailure;
        Size desired{};
        bool measuring{}, arranging{}, detached{}, pendingLoad{};
        std::map<int64_t, std::pair<std::wstring_view, void*>> handlers;
    };
}

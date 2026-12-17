// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UIElement.mux.g.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/Manipulation.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/CompositionState.h"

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
        Visual self();
        static UIElement& node(Visual const& value);
        float layoutScale{ 1 };
        std::optional<Rect> local_clip();
        virtual Visuals children();
        virtual void context_changed();
        virtual void changing_root(bool);
        virtual void loaded(bool, bool);
        virtual void prepare();
        virtual void paint(Surface&, Rect const&, double);
        virtual Size measure_core(Size size);
        virtual void arrange_core(Rect const&);
        Peer create_peer();
        virtual Peer OnCreateAutomationPeer();
        virtual bool enabled();
        virtual void invoke();
        static Input::ManipulationModes DefaultManipulationMode();
        static double DefaultOpacity();
        static bool DefaultIsHitTestVisible();
        static bool DefaultIsTapEnabled();
        static bool DefaultIsDoubleTapEnabled();
        static bool DefaultIsRightTapEnabled();
        static bool DefaultIsHoldingEnabled();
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
        void InvalidateArrange();
        void UpdateLayout();
        Size DesiredSize();
        Size RenderSize();
        winrt::Windows::Foundation::Numerics::float3 ActualOffset();
        winrt::Windows::Foundation::Numerics::float2 ActualSize();
        Xaml::XamlRoot XamlRoot();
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
        Vector Translation();
        void Translation(Vector const& value);
        float rotation{};
        float Rotation();
        void Rotation(float value);
        Vector scale{ 1, 1, 1 };
        Vector Scale();
        void Scale(Vector const& value);
        Vector rotationAxis{ 0, 0, 1 };
        Vector RotationAxis();
        void RotationAxis(Vector const& value);
        Vector centerPoint{};
        Vector CenterPoint();
        void CenterPoint(Vector const& value);
        Matrix transformMatrix{ Matrix::identity() };
        Matrix TransformMatrix();
        void TransformMatrix(Matrix const& value);
        Xaml::ScalarTransition opacityTransition{ nullptr };
        Xaml::ScalarTransition OpacityTransition();
        void OpacityTransition(Xaml::ScalarTransition const& value);
        Xaml::ScalarTransition rotationTransition{ nullptr };
        Xaml::ScalarTransition RotationTransition();
        void RotationTransition(Xaml::ScalarTransition const& value);
        Xaml::Vector3Transition translationTransition{ nullptr };
        Xaml::Vector3Transition TranslationTransition();
        void TranslationTransition(Xaml::Vector3Transition const& value);
        Xaml::Vector3Transition scaleTransition{ nullptr };
        Xaml::Vector3Transition ScaleTransition();
        void ScaleTransition(Xaml::Vector3Transition const& value);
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
        virtual void OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const&);
        virtual void OnDisconnectVisualChildren();
        void disconnect_visual_children();
        using Points = winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::Point>;
        virtual winrt::Windows::Foundation::Collections::IIterable<Points> FindSubElementsForTouchTargeting(
            winrt::Windows::Foundation::Point const&, Rect const&);
        using TabChildren = winrt::Windows::Foundation::Collections::IIterable<Xaml::DependencyObject>;
        TabChildren GetChildrenInTabFocusOrder();
        TabChildren tab_children();
        static int32_t DefaultTabIndex();
        bool Focus(Xaml::FocusState const& state);
        void set_focus(Xaml::FocusState state, bool notify, guid correlation = {});
        void notify_focus(bool gained, guid correlation = {});
        UI::Input::InputCursor ProtectedCursor();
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
        Visual visual_parent() const;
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

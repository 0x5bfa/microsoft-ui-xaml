// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/ElementCompositionPreview.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/CompositionState.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    using Preview = ElementCompositionPreview;
    using Node = Xaml::implementation::UIElement;
    using State = mux::runtime::CompositionState;

    static Node& checked(Xaml::UIElement const& element)
    {
        if (!element) throw hresult_invalid_argument();
        auto& owner = Node::node(element);
        owner.tracking.check_thread();
        return owner;
    }

    static State& state(Xaml::UIElement const& element)
    {
        auto& owner = checked(element);
        if (!owner.compositionState)
        {
            owner.compositionState = std::make_shared<State>();
            owner.compositionState->visible = owner.presented.has_value();
        }
        return *owner.compositionState;
    }

    Preview::Visual Preview::GetElementVisual(Element const& element)
    {
        return checked(element).GetVisualInternal();
    }

    Preview::Visual Preview::GetElementChildVisual(Element const& element)
    {
        auto& owner = checked(element);
        return owner.compositionState ? owner.compositionState->child : nullptr;
    }

    void Preview::SetElementChildVisual(Element const& element, Visual const& visual)
    {
        auto& owner = checked(element);
        auto& child = state(element).child;
        if (child == visual) return;
        auto container = owner.GetVisualInternal().as<UI::Composition::ContainerVisual>();
        if (visual)
        {
            if (visual.Parent() || visual.Compositor() != container.Compositor()) throw hresult_invalid_argument();
            container.Children().InsertAtTop(visual);
        }
        if (child) if (auto parent = child.Parent()) parent.Children().Remove(child);
        child = visual;
        owner.InvalidateArrange();
    }

    void Preview::SetImplicitShowAnimation(Element const& element, Animation const& animation)
    {
        state(element).show = animation;
    }

    void Preview::SetImplicitHideAnimation(Element const& element, Animation const& animation)
    {
        state(element).hide = animation;
    }

    void Preview::SetIsTranslationEnabled(Element const& element, bool value)
    {
        auto& data = state(element);
        if (data.translating == value) return;
        auto target = GetElementVisual(element);
        if (value)
        {
            auto properties = target.Properties();
            Node::Vector translation{};
            if (properties.TryGetVector3(L"Translation", translation) != UI::Composition::CompositionGetValueStatus::Succeeded)
                properties.InsertVector3(L"Translation", {});
            properties.InsertVector3(L"LayoutOffset", target.Offset());
            auto expression = target.Compositor().CreateExpressionAnimation(L"v.LayoutOffset + v.Translation");
            expression.SetReferenceParameter(L"v", properties);
            target.StartAnimation(L"Offset", expression);
        }
        else target.StopAnimation(L"Offset");
        data.translating = value;
        checked(element).sync_visual();
    }

    Preview::Properties Preview::GetScrollViewerManipulationPropertySet(Controls::ScrollViewer const& viewer)
    {
        auto& data = state(viewer);
        if (!data.scrolling)
        {
            data.scrolling = GetElementVisual(viewer).Compositor().CreatePropertySet();
            auto update = [properties = data.scrolling](Xaml::DependencyObject const& target, Xaml::DependencyProperty const&)
            {
                auto scroll = target.as<Controls::ScrollViewer>();
                properties.InsertVector3(L"Translation", { -float(scroll.HorizontalOffset()), -float(scroll.VerticalOffset()), 0 });
                properties.InsertVector3(L"Scale", { scroll.ZoomFactor(), scroll.ZoomFactor(), 1 });
            };
            update(viewer, nullptr);
            viewer.RegisterPropertyChangedCallback(Controls::ScrollViewer::HorizontalOffsetProperty(), update);
            viewer.RegisterPropertyChangedCallback(Controls::ScrollViewer::VerticalOffsetProperty(), update);
            viewer.RegisterPropertyChangedCallback(Controls::ScrollViewer::ZoomFactorProperty(), update);
        }
        return data.scrolling;
    }

    Preview::Properties Preview::GetPointerPositionPropertySet(Element const& element)
    {
        auto& data = state(element);
        if (!data.pointer)
        {
            data.pointer = GetElementVisual(element).Compositor().CreatePropertySet();
            data.pointer.InsertVector3(L"Position", {});
            Input::PointerEventHandler handler = [properties = data.pointer](auto const& sender, auto const& args)
            {
                auto point = args.GetCurrentPoint(sender.template as<Element>()).Position();
                properties.InsertVector3(L"Position", { point.X, point.Y, 0 });
            };
            checked(element).AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerEntered", handler, true);
            checked(element).AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerMoved", handler, true);
            checked(element).AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed", handler, true);
            checked(element).AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerReleased", handler, true);
        }
        // Each caller may animate or close the returned set independently.
        auto compositor = data.pointer.Compositor();
        auto copy = compositor.CreatePropertySet();
        copy.InsertVector3(L"Position", {});
        auto expression = compositor.CreateExpressionAnimation(L"hover.Position");
        expression.SetReferenceParameter(L"hover", data.pointer);
        copy.StartAnimation(L"Position", expression);
        return copy;
    }
}

namespace mux::runtime
{
    void CompositionState::present(xaml::UIElement const& element, bool showing)
    {
        if (std::exchange(visible, showing) == showing) return;
        auto version = ++revision;
        auto& item = xaml::implementation::UIElement::node(element);
        auto animation = showing ? show : hide;
        if (!animation || !item.compositionVisual) return;
        namespace comp = winrt::Microsoft::UI::Composition;
        auto batch = item.compositionVisual.Compositor().CreateScopedBatch(comp::CompositionBatchTypes::Animation);
        if (!showing)
        {
            batch.Completed([weak = winrt::make_weak(element), version](auto const&, auto const&)
            {
                auto target = weak.get();
                if (!target) return;
                auto& item = xaml::implementation::UIElement::node(target);
                if (!item.compositionState || item.compositionState->revision != version) return;
                if (auto parent = item.compositionVisual.Parent()) parent.Children().Remove(item.compositionVisual);
            });
        }
        try { item.StartAnimation(animation); }
        catch (...) { batch.End(); throw; }
        batch.End();
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/PlaneProjection/ProjectionMatrix.h"
#include "framework/XamlRoot/XamlRoot.h"
#include "framework/VisualStateManager/VisualStateManager.h"
#include "framework/TriggerBase/TriggerCollection/TriggerCollection.h"
#include "framework/RoutedEvent/RoutedEvent.h"
#include "media/animation/Storyboard/Storyboard.h"
#include "framework/FrameworkElement/FrameworkElement.h"
#include "framework/FrameworkElement/FrameworkElementEx/FrameworkElementEx.h"
#include "controls/PanelEx/PanelEx.h"
#include "input/KeyboardAccelerator/AcceleratorRouting.h"
#include "framework/RoutedEvent/RoutedEventArgs/RoutedEventArgs.h"
#include "framework/FrameworkElement/SizeChangedEventArgs/SizeChangedEventArgs.h"
#include "media/Transform/Transform.h"
#include "framework/UIElement/UIElement.h"
#include "framework/VisualStateManager/LayoutTransitionElementUtilities/Transitions.h"
#include "core/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_FROM_UIELEMENTLAYOUT_1
#include "framework/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_UIELEMENTLAYOUT_1

#define WINUI_XAML_UIELEMENTLAYOUT_1
#include "framework/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_UIELEMENTLAYOUT_1

#define WINUI_XAML_FROM_UIELEMENTLAYOUT_2
#include "framework/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_UIELEMENTLAYOUT_2

    thread_local weak_ref<UIElement::Visual> UIElement::layoutFailure;
    static thread_local uint32_t layoutDepth{};

    struct LayoutPass
    {
        LayoutPass() { if (!layoutDepth++) UIElement::layoutFailure = {}; }
        ~LayoutPass() { --layoutDepth; }
    };

#define WINUI_XAML_FROM_UIELEMENTLAYOUT_3
#include "framework/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_UIELEMENTLAYOUT_3

    static float dimension(double offered, double requested, double minimum, double maximum)
    {
        return float(std::max(minimum, std::min(maximum, std::isnan(requested) ? offered : requested)));
    }

#define WINUI_XAML_FROM_UIELEMENTLAYOUT_4
#include "framework/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_UIELEMENTLAYOUT_4

    template<class Element> static Object initial_dimension(Element& owner, Property const& key)
    {
        // Actual dimensions are computed from layout storage. Without it a
        // detached element falls back to its constrained explicit dimensions.
        if (&key == &Element::ActualWidthDescriptor)
            return box_value(double(owner.detached ? dimension(0, owner.Width(), owner.MinWidth(), owner.MaxWidth()) : owner.bounds.Width));
        if (&key == &Element::ActualHeightDescriptor)
            return box_value(double(owner.detached ? dimension(0, owner.Height(), owner.MinHeight(), owner.MaxHeight()) : owner.bounds.Height));
        return owner.UIElement::initial(key);
    }

    template<class Element, class Measure> static Size measure_box(Element& owner, Size size, Measure measure)
    {
        auto m = owner.Margin();
        float x = float(m.Left + m.Right), y = float(m.Top + m.Bottom);
        auto result = measure({
            dimension(size.Width - x, owner.Width(), owner.MinWidth(), owner.MaxWidth()),
            dimension(size.Height - y, owner.Height(), owner.MinHeight(), owner.MaxHeight()) });
        return { std::clamp(dimension(result.Width, owner.Width(), owner.MinWidth(), owner.MaxWidth()) + x, 0.f, size.Width),
            std::clamp(dimension(result.Height, owner.Height(), owner.MinHeight(), owner.MaxHeight()) + y, 0.f, size.Height) };
    }

    template<class Element, class Arrange> static Size arrange_box(Element& owner, Rect const& rect, Arrange arrange)
    {
        auto m = owner.Margin();
        auto w = float(m.Left + m.Right), h = float(m.Top + m.Bottom);
        auto x = std::max(0.f, rect.Width - w), y = std::max(0.f, rect.Height - h);
        auto horizontal = owner.HorizontalAlignment();
        auto vertical = owner.VerticalAlignment();
        auto result = arrange({
            dimension(horizontal == Xaml::HorizontalAlignment::Stretch ? x : owner.desired.Width - w, owner.Width(), owner.MinWidth(), owner.MaxWidth()),
            dimension(vertical == Xaml::VerticalAlignment::Stretch ? y : owner.desired.Height - h, owner.Height(), owner.MinHeight(), owner.MaxHeight()) });
        if (owner.Visibility() == Xaml::Visibility::Collapsed) result = {};
        x = (x - result.Width) * (horizontal == Xaml::HorizontalAlignment::Left ? 0.f :
            horizontal == Xaml::HorizontalAlignment::Right ? 1.f : .5f);
        y = (y - result.Height) * (vertical == Xaml::VerticalAlignment::Top ? 0.f :
            vertical == Xaml::VerticalAlignment::Bottom ? 1.f : .5f);
        owner.bounds = { rect.X + float(m.Left) + x, rect.Y + float(m.Top) + y, result.Width, result.Height };
        return result;
    }

#define WINUI_XAML_UIELEMENTLAYOUT_2
#include "framework/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_UIELEMENTLAYOUT_2

    static Size measure_panel(UIElement& panel, Size available)
    {
        Size result{};
        for (auto const& child : panel.children())
        {
            child.Measure(available);
            result.Width = std::max(result.Width, child.DesiredSize().Width);
            result.Height = std::max(result.Height, child.DesiredSize().Height);
        }
        return result;
    }

    static Size arrange_panel(UIElement& panel, Size size)
    {
        for (auto const& child : panel.children()) child.Arrange({ 0, 0, size.Width, size.Height });
        return size;
    }

#define WINUI_XAML_UIELEMENTLAYOUT
#include "controls/PanelEx/PanelEx.cpp"
#undef WINUI_XAML_UIELEMENTLAYOUT

#define WINUI_XAML_UIELEMENTLAYOUT
#include "framework/FrameworkElement/FrameworkElementEx/FrameworkElementEx.cpp"
#undef WINUI_XAML_UIELEMENTLAYOUT

#define WINUI_XAML_UIELEMENTLAYOUT_3
#include "framework/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_UIELEMENTLAYOUT_3
}

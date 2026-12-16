// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/PlaneProjection/ProjectionMatrix.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.h"
#include "runtime/Microsoft.UI.Xaml/TriggerCollection/TriggerCollection.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEvent/RoutedEvent.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElementEx/FrameworkElementEx.h"
#include "runtime/Microsoft.UI.Xaml/PanelEx/PanelEx.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml/SizeChangedEventArgs/SizeChangedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml.Media/Transform/Transform.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "runtime/Microsoft.UI.Xaml.Internal/LayoutTransitionElementUtilities/Transitions.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;

    void UIElement::changed(Property const&) { InvalidateMeasure(); }

    void UIElement::validate_child(Visual const& value)
    {
        if (!value || node(value).association.get()) throw hresult_invalid_argument();
        if (value.XamlRoot()) transitions::interrupt_unload(node(value));
        if (value.XamlRoot()) throw hresult_invalid_argument();
        for (auto current = self(); current; current = node(current).visual_parent())
            if (current == value) throw hresult_invalid_argument();
    }

    void UIElement::adopt(Visual const& value)
    {
        auto& child = node(value);
        child.association = self();
        child.context_changed();
        child.connect(root.get());
        InvalidateMeasure();
    }

    void UIElement::orphan(Visual const& value)
    {
        auto& child = node(value);
        if (!transitions::unload(child)) child.connect(nullptr);
        child.association = {};
        child.layoutScale = 1;
        child.context_changed();
        InvalidateMeasure();
    }

    void UIElement::connect(Xaml::XamlRoot const& value)
    {
        if (root.get() == value) return;
        if (!value) transitions::cancel(*this);
        // Loaded can be deferred or skipped entirely when there are no listeners.
        changing_root(!!value);
        bool deferUnload{};
        if (auto old = host())
        {
            deferUnload = old->composition && !old->closing;
            if (std::exchange(pendingLoad, false))
                std::erase_if(old->entering, [target = self()](auto const& item) { return item.get() == target; });
            connect_lights(false);
            automation_disconnected(self());
            old->leaving(self());
        }
        root = value;
        presented.reset();
        detached = !value;
        if (value)
        {
            connect_lights(true);
            accelerators::connected(self());
            // Resolve inherited and implicit styles when connected. Realize a
            // control's template only if layout actually visits that branch.
            if (auto element = self().try_as<Xaml::FrameworkElement>())
            {
                auto framework = get_self<FrameworkElement>(element);
                framework->FrameworkElement::prepare();
                if (auto owner = host(); owner && owner->composition &&
                    (framework->triggers.get() || has_handler(L"Microsoft.UI.Xaml.FrameworkElement.Loaded")))
                {
                    pendingLoad = true;
                    owner->entering.emplace_back(self());
                }
            }
        }
        else
        {
            desired = {};
            bounds = {};
        }
        for (auto const& child : children()) node(child).connect(value);
        if (compositionState && !compositionState->overlays.empty()) compositionState->connect_transitions(value);
        if (!value || !host() || !host()->composition) loaded(!!value, deferUnload);
    }

    Xaml::TriggerCollection FrameworkElement::Triggers()
    {
        if (!triggers.get()) triggers.set(make<TriggerCollection>());
        return triggers.get();
    }

    void FrameworkElement::loaded(bool live, bool deferred)
    {
        if (live) pendingLoad = false;
        if (live && triggers.get())
        {
            for (auto const& trigger : triggers.get())
                if (auto onLoad = trigger.try_as<Xaml::EventTrigger>())
                {
                    auto id = onLoad.RoutedEvent();
                    if (id && get_self<RoutedEvent>(id)->name != L"Microsoft.UI.Xaml.FrameworkElement.Loaded") continue;
                    for (auto const& action : onLoad.Actions())
                        if (auto begin = action.try_as<Media::Animation::BeginStoryboard>())
                            if (auto story = begin.Storyboard())
                                get_self<Media::Animation::implementation::Storyboard>(story)->begin(element());
                }
        }
        auto args = make_self<RoutedEventArgs>();
        args->original.set(self());
        auto name = live ? L"Microsoft.UI.Xaml.FrameworkElement.Loaded" : L"Microsoft.UI.Xaml.FrameworkElement.Unloaded";
        if (deferred)
            queue_event<Xaml::RoutedEventHandler>(name, self(), args.as<Xaml::RoutedEventArgs>(),
                UI::Dispatching::DispatcherQueuePriority::High);
        else raise<Xaml::RoutedEventHandler>(name, self(), args.as<Xaml::RoutedEventArgs>());
    }

    Object FrameworkElement::FindName(hstring const& name)
    {
        if (name.empty()) return nullptr;
        auto scope = element();
        while (!get_self<FrameworkElement>(scope)->scopeRoot)
        {
            auto owner = node(scope).visual_parent().try_as<Element>();
            if (!owner) break;
            scope = owner;
        }
        return get_self<FrameworkElement>(scope)->find_in_scope(name);
    }

    Object FrameworkElement::find_in_scope(hstring const& name)
    {
        if (Name() == name) return self();
        if (auto entry = namedObjects.find(name); entry != namedObjects.end())
        {
            if (auto value = entry->second()) return value;
        }
        for (auto& child : children())
            if (auto fe = child.try_as<Element>())
            {
                auto item = get_self<FrameworkElement>(fe);
                if (!item->scopeRoot)
                    if (auto found = item->find_in_scope(name)) return found;
            }
        return nullptr;
    }

    Host* UIElement::host()
    {
        auto value = root.get();
        return value ? get_self<implementation::XamlRoot>(value)->host : nullptr;
    }

    void UIElement::XamlRoot(Xaml::XamlRoot const& value)
    {
        if (association.get() || (root.get() && value && root.get() != value)) throw hresult_invalid_argument();
        connect(value);
    }

    double UIElement::RasterizationScale() { return root.get() ? root.get().RasterizationScale() : 1; }
    void UIElement::RasterizationScale(double scale)
    {
        if (!host()) throw hresult_illegal_method_call();
        host()->resize(root.get().Size(), scale);
    }

    void UIElement::InvalidateMeasure()
    {
        tracking.check_thread();
        if (auto owner = host()) owner->invalidate();
    }

    void UIElement::UpdateLayout() { if (auto owner = host()) owner->render(); }

    thread_local weak_ref<UIElement::Visual> UIElement::layoutFailure;
    static thread_local uint32_t layoutDepth{};

    struct LayoutPass
    {
        LayoutPass() { if (!layoutDepth++) UIElement::layoutFailure = {}; }
        ~LayoutPass() { --layoutDepth; }
    };

    void UIElement::Measure(Size const& size)
    {
        tracking.check_thread();
        if (measuring || !(size.Width >= 0 && size.Height >= 0)) throw hresult_invalid_argument();
        detached = false;
        LayoutPass pass;
        availableSize = size;
        measuring = true;
        try
        {
            prepare();
            desired = Visibility() == Xaml::Visibility::Collapsed ? Size{} : measure_core(size);
        }
        catch (...)
        {
            measuring = false;
            if (!layoutFailure.get()) layoutFailure = self();
            throw;
        }
        measuring = false;
    }

    void UIElement::Arrange(Rect const& rect)
    {
        tracking.check_thread();
        if (arranging || !(rect.Width >= 0 && rect.Height >= 0) || !std::isfinite(rect.Width + rect.Height))
            throw hresult_invalid_argument();
        detached = false;
        LayoutPass pass;
        layoutSlot = rect;
        arranging = true;
        try { arrange_core(Visibility() == Xaml::Visibility::Collapsed ? Rect{} : rect); }
        catch (...)
        {
            arranging = false;
            if (!layoutFailure.get()) layoutFailure = self();
            throw;
        }
        arranging = false;
    }

    UIElement::Visuals UIElement::stacking_order()
    {
        auto list = children();
        // Sorting a snapshot leaves the collection, layout and tab order intact.
        std::stable_sort(list.begin(), list.end(), [](auto const& a, auto const& b)
        {
            return Controls::Canvas::GetZIndex(a) < Controls::Canvas::GetZIndex(b);
        });
        return list;
    }

    std::optional<Rect> UIElement::local_clip()
    {
        if (auto clip = Clip()) return clip.Bounds();
        auto element = self();
        if (element.try_as<Controls::IScrollAnchorProvider>())
        {
            auto permits_overflow = []<typename T>(T const& view)
            {
                if constexpr (requires { view.CanContentRenderOutsideBounds(); })
                    return view && view.CanContentRenderOutsideBounds();
                return false;
            };
            if (permits_overflow(element.try_as<Controls::Primitives::ScrollPresenter>()) ||
                permits_overflow(element.try_as<Controls::ScrollView>())) return std::nullopt;
            return Rect{ 0, 0, bounds.Width, bounds.Height };
        }
        return std::nullopt;
    }

    Affine UIElement::render_transform()
    {
        if (auto transform = RenderTransform())
        {
            auto origin = RenderTransformOrigin();
            auto x = origin.X * bounds.Width, y = origin.Y * bounds.Height;
            return Affine::Translation(-x, -y) * get_self<Media::implementation::Transform>(transform)->matrix() *
                Affine::Translation(x, y);
        }
        return Affine::Identity();
    }

    Affine UIElement::world_transform()
    {
        auto result = Affine::Identity();
        for (auto element = self(); element; element = node(element).visual_parent())
        {
            auto& item = node(element);
            auto offset = item.ActualOffset() + item.Translation();
            auto center = item.CenterPoint();
            auto scale = item.Scale();
            auto m = mux::runtime::element_matrix(element, item.bounds.Width, item.bounds.Height);
            result = result * item.render_transform() * Affine(m.m11, m.m12, m.m21, m.m22, m.m41, m.m42) *
                Affine::Scale(scale.x, scale.y, { center.x, center.y }) *
                Affine::Rotation(item.Rotation(), { center.x, center.y }) *
                Affine::Scale(item.layoutScale, item.layoutScale) * Affine::Translation(offset.x, offset.y);
        }
        return result;
    }

    Media::GeneralTransform UIElement::TransformToVisual(Visual const& visual)
    {
        tracking.check_thread();
        auto result = world_transform();
        if (visual)
        {
            if (visual.XamlRoot() != XamlRoot()) throw hresult_invalid_argument();
            auto inverse = node(visual).world_transform();
            if (!inverse.Invert()) throw hresult_invalid_argument();
            result = result * inverse;
        }
        return Media::implementation::Transform::project(result);
    }

    Media::GeneralTransform UIElement::try_inverse_world_transform()
    {
        tracking.check_thread();
        auto inverse = world_transform();
        if (!inverse.Invert()) return nullptr;
        return Media::implementation::Transform::project(inverse);
    }

    Rect UIElement::absolute()
    {
        auto transform = world_transform();
        auto a = transform.TransformPoint({ 0, 0 });
        auto b = transform.TransformPoint({ bounds.Width, 0 });
        auto c = transform.TransformPoint({ 0, bounds.Height });
        auto d = transform.TransformPoint({ bounds.Width, bounds.Height });
        auto x = std::min({ a.x, b.x, c.x, d.x }), y = std::min({ a.y, b.y, c.y, d.y });
        return { x, y, std::max({ a.x, b.x, c.x, d.x }) - x, std::max({ a.y, b.y, c.y, d.y }) - y };
    }

    static float dimension(double offered, double requested, double minimum, double maximum)
    {
        return float(std::max(minimum, std::min(maximum, std::isnan(requested) ? offered : requested)));
    }

    winrt::Windows::Foundation::Numerics::float2 UIElement::ActualSize()
    {
        if (detached)
            if (auto element = self().try_as<Xaml::FrameworkElement>())
                return { float(element.ActualWidth()), float(element.ActualHeight()) };
        return { bounds.Width, bounds.Height };
    }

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

    Object FrameworkElement::initial(Property const& key) { return initial_dimension(*this, key); }

    Size FrameworkElement::measure_core(Size size)
    {
        return measure_box(*this, size, [this](Size value) { return overridable().MeasureOverride(value); });
    }

    void FrameworkElement::arrange_core(Rect const& rect)
    {
        if (groups.get())
        {
            auto owner = XamlRoot();
            VisualStateManager::evaluate(element(), owner ? owner.Size() : Size{ rect.Width, rect.Height });
        }
        auto previous = RenderSize();
        auto result = arrange_box(*this, rect, [this](Size value) { return overridable().ArrangeOverride(value); });
        if (previous != result)
        {
            auto args = make_self<SizeChangedEventArgs>(previous, result);
            args->original.set(self());
            raise<Xaml::SizeChangedEventHandler>(L"Microsoft.UI.Xaml.FrameworkElement.SizeChanged",
                self(), args.as<Xaml::SizeChangedEventArgs>());
        }
        raise<winrt::Windows::Foundation::EventHandler<Object>>(
            L"Microsoft.UI.Xaml.FrameworkElement.LayoutUpdated", self(), Object{ nullptr });
    }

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

    Object PanelEx::initial(Property const& key) { return initial_dimension(*this, key); }
    Size PanelEx::measure_core(Size size)
    {
        return measure_box(*this, size, [this](Size value) { return measure_panel(*this, value); });
    }
    void PanelEx::arrange_core(Rect const& rect)
    {
        arrange_box(*this, rect, [this](Size value) { return arrange_panel(*this, value); });
    }

    Object FrameworkElementEx::initial(Property const& key) { return initial_dimension(*this, key); }
    Size FrameworkElementEx::measure_core(Size size)
    {
        return measure_box(*this, size, [this](Size value) { return measure_panel(*this, value); });
    }
    void FrameworkElementEx::arrange_core(Rect const& rect)
    {
        arrange_box(*this, rect, [this](Size value) { return arrange_panel(*this, value); });
    }

    Size FrameworkElement::MeasureOverride(Size const& size)
    {
        auto m = inset();
        Size result{};
        auto w = float(m.Left + m.Right), h = float(m.Top + m.Bottom);
        for (auto const& child : children())
        {
            child.Measure({ std::max(0.f, size.Width - w), std::max(0.f, size.Height - h) });
            result.Width = std::max(result.Width, child.DesiredSize().Width);
            result.Height = std::max(result.Height, child.DesiredSize().Height);
        }
        return { result.Width + w, result.Height + h };
    }

    Size FrameworkElement::ArrangeOverride(Size const& size)
    {
        auto m = inset();
        for (auto& child : children())
            child.Arrange({ float(m.Left), float(m.Top), std::max(0.f, size.Width - float(m.Left + m.Right)),
                std::max(0.f, size.Height - float(m.Top + m.Bottom)) });
        return size;
    }
}

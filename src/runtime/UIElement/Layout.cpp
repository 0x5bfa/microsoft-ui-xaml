// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/PlaneProjection/ProjectionMatrix.h"
#include "runtime/XamlRoot/XamlRoot.mux.h"
#include "runtime/VisualStateManager/VisualStateManager.mux.h"
#include "runtime/TriggerCollection/TriggerCollection.mux.h"
#include "runtime/RoutedEvent/RoutedEvent.mux.h"
#include "runtime/Storyboard/Storyboard.mux.h"
#include "runtime/FrameworkElement/FrameworkElement.mux.h"
#include "runtime/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/SizeChangedEventArgs/SizeChangedEventArgs.mux.h"
#include "runtime/Transform/Transform.mux.h"
#include "runtime/UIElement/UIElement.mux.h"
#include "runtime/WinRT/Host.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;

    static Identifier color_property(Media::Brush const& brush)
    {
        if (brush.try_as<Media::SolidColorBrush>()) return Media::SolidColorBrush::ColorProperty();
        if (brush.try_as<Media::XamlCompositionBrushBase>()) return Media::XamlCompositionBrushBase::FallbackColorProperty();
        return nullptr;
    }

    void UIElement::BrushSubscription::disconnect() noexcept
    {
        try
        {
            if (auto value = brush.get())
            {
                value.UnregisterPropertyChangedCallback(Media::Brush::OpacityProperty(), opacity);
                if (color) value.UnregisterPropertyChangedCallback(color_property(value), color);
            }
        }
        catch (hresult_error const&) { /* The brush has disconnected. */ }
    }

    UIElement::~UIElement()
    {
        for (auto& [key, entry] : brushes) entry.disconnect();
    }

    void UIElement::replaced(Property const& key, Object const&, Object const& next)
    {
        if (auto it = brushes.find(&key); it != brushes.end())
        {
            it->second.disconnect();
            brushes.erase(it);
        }
        if (key.excludedFromVisualTree || !next) return;
        if (auto brush = next.try_as<Media::Brush>())
        {
            auto& entry = brushes[&key];
            entry.brush = brush;
            Xaml::DependencyPropertyChangedCallback invalidate = [weak = get_weak()](auto&, auto&)
            {
                if (auto target = weak.get()) target->InvalidateMeasure();
            };
            entry.opacity = brush.RegisterPropertyChangedCallback(Media::Brush::OpacityProperty(), invalidate);
            if (auto property = color_property(brush))
                entry.color = brush.RegisterPropertyChangedCallback(property, invalidate);
        }
    }

    void UIElement::changed(Property const&) { InvalidateMeasure(); }

    void UIElement::validate_child(Visual const& value)
    {
        if (!value || node(value).association.get() || value.XamlRoot()) throw hresult_invalid_argument();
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
        child.connect(nullptr);
        child.association = {};
        child.layoutScale = 1;
        child.context_changed();
        InvalidateMeasure();
    }

    void UIElement::connect(Xaml::XamlRoot const& value)
    {
        if (root.get() == value) return;
        // Loaded can be deferred or skipped entirely when there are no listeners.
        changing_root(!!value);
        bool deferUnload{};
        if (auto old = host())
        {
            deferUnload = old->composition && !old->closing;
            if (std::exchange(pendingLoad, false))
                std::erase_if(old->entering, [target = self()](auto const& item) { return item.get() == target; });
            automation_disconnected(self());
            old->leaving(self());
        }
        root = value;
        presented.reset();
        detached = !value;
        if (value)
        {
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
        if (self().try_as<Controls::IScrollAnchorProvider>()) return Rect{ 0, 0, bounds.Width, bounds.Height };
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

    Object FrameworkElement::initial(Property const& key)
    {
        // Actual dimensions are computed from layout storage. Without it a
        // detached element falls back to its constrained explicit dimensions.
        if (&key == &ActualWidthDescriptor)
            return box_value(double(detached ? dimension(0, Width(), MinWidth(), MaxWidth()) : bounds.Width));
        if (&key == &ActualHeightDescriptor)
            return box_value(double(detached ? dimension(0, Height(), MinHeight(), MaxHeight()) : bounds.Height));
        return UIElement::initial(key);
    }

    Size FrameworkElement::measure_core(Size size)
    {
        auto m = Margin();
        float x = float(m.Left + m.Right), y = float(m.Top + m.Bottom);
        auto result = overridable().MeasureOverride({
            dimension(size.Width - x, Width(), MinWidth(), MaxWidth()),
            dimension(size.Height - y, Height(), MinHeight(), MaxHeight()) });
        return { std::clamp(dimension(result.Width, Width(), MinWidth(), MaxWidth()) + x, 0.f, size.Width),
            std::clamp(dimension(result.Height, Height(), MinHeight(), MaxHeight()) + y, 0.f, size.Height) };
    }

    void FrameworkElement::arrange_core(Rect const& rect)
    {
        if (groups.get())
        {
            auto owner = XamlRoot();
            VisualStateManager::evaluate(element(), owner ? owner.Size() : Size{ rect.Width, rect.Height });
        }
        auto m = Margin();
        auto w = float(m.Left + m.Right), h = float(m.Top + m.Bottom);
        auto x = std::max(0.f, rect.Width - w), y = std::max(0.f, rect.Height - h);
        auto horizontal = HorizontalAlignment();
        auto vertical = VerticalAlignment();
        auto result = overridable().ArrangeOverride({
            dimension(horizontal == Xaml::HorizontalAlignment::Stretch ? x : desired.Width - w, Width(), MinWidth(), MaxWidth()),
            dimension(vertical == Xaml::VerticalAlignment::Stretch ? y : desired.Height - h, Height(), MinHeight(), MaxHeight()) });
        if (Visibility() == Xaml::Visibility::Collapsed) result = {};
        x = (x - result.Width) * (horizontal == Xaml::HorizontalAlignment::Left ? 0.f :
            horizontal == Xaml::HorizontalAlignment::Right ? 1.f : .5f);
        y = (y - result.Height) * (vertical == Xaml::VerticalAlignment::Top ? 0.f :
            vertical == Xaml::VerticalAlignment::Bottom ? 1.f : .5f);
        auto previous = RenderSize();
        bounds = { rect.X + float(m.Left) + x, rect.Y + float(m.Top) + y, result.Width, result.Height };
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

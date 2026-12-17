// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_XAMLLIGHT_1)
    UIElement::Object UIElement::initial(Property const& key)
    {
        if (&key == &Media::implementation::RevealBrush::StateDescriptor)
        {
            // Install the observer once on first access, including a direct
            // SetValue by the visual state system. Keep the local value unset.
            auto value = DependencyObject::initial(key);
            initialize(key, value);
            RegisterPropertyChangedCallback(mux::runtime::property(key),
                [](Xaml::DependencyObject const& sender, Xaml::DependencyProperty const&)
                {
                    UI::Private::Media::implementation::RevealHoverLight::state_changed(sender.as<Xaml::UIElement>());
                });
            return value;
        }
        if (&key != &LightsDescriptor) return DependencyObject::initial(key);
        if (!lightList)
        {
            auto list = make_self<mux::runtime::ObjectVector<Media::XamlLight>>();
            list->validate = [](auto const&, auto const& next)
            {
                std::set<Media::XamlLight> unique;
                for (auto const& light : next)
                    if (!light || !unique.insert(light).second) throw hresult_invalid_argument();
            };
            list->changed = [weak = get_weak()](auto const& previous, auto const& next)
            {
                auto item = weak.get();
                if (!item || !item->XamlRoot()) return;
                auto element = item->self();
                for (auto const& light : previous)
                    if (std::find(next.begin(), next.end(), light) == next.end())
                        get_self<LightImpl>(light)->connect(element, false);
                for (auto const& light : next)
                    if (std::find(previous.begin(), previous.end(), light) == previous.end())
                        get_self<LightImpl>(light)->connect(element, true);
                item->InvalidateArrange();
            };
            lightList = std::make_unique<mux::runtime::tracker_ref<LightVector>>(tracking);
            lightList->set(list.as<LightVector>());
        }
        return lightList->get();
    }
#elif defined(WINUI_XAML_FROM_XAMLLIGHT_2)
    void UIElement::connect_lights(bool connected)
    {
        connect_brushes(*this, connected);
        if (lightList)
            for (auto const& light : lightList->get().GetView()) get_self<LightImpl>(light)->connect(self(), connected);
    }

    void UIElement::apply_lights()
    {
        // Styles, templates and direct assignments can introduce brushes
        // after the element was first connected to the island.
        connect_brushes(*this, true);
        if (lightList)
            for (auto const& light : lightList->get().GetView()) get_self<LightImpl>(light)->begin_frame();
        if (lightTargets.empty() && brushes.empty()) return;
        for (auto parent = self(); parent; parent = node(parent).visual_parent())
            if (auto const& list = node(parent).lightList)
                for (auto const& light : list->get().GetView()) get_self<LightImpl>(light)->target(self());
    }
#elif defined(WINUI_XAML_FROM_DRAGSOURCE)
    drag::Operation UIElement::StartDragAsync(UI::Input::PointerPoint point)
    {
        tracking.check_thread();
        if (!point) throw hresult_invalid_argument();
        auto element = self();
        auto root = XamlRoot();
        if (!root || !root.ContentIsland()) throw hresult_illegal_method_call();
        auto manager = drag::platform::DragDropManager::GetForIsland(root.ContentIsland());
        drag::platform::DragOperation operation;
        auto data = make_self<DragStartingEventArgs>();
        data->original.set(element);
        data->position = point.Position();
        data->data.set(operation.Data());
        auto visual = make_self<DragUI>();
        visual->content = operation;
        data->visual.set(visual.as<Xaml::DragUI>());
        using Start = winrt::Windows::Foundation::TypedEventHandler<Visual, Xaml::DragStartingEventArgs>;
        raise<Start>(L"Microsoft.UI.Xaml.UIElement.DragStarting", element, data.as<Xaml::DragStartingEventArgs>());
        co_await data->pending->finish();
        if (data->Cancel() || element.XamlRoot() != root) co_return Operation::None;

        operation.AllowedOperations(data->allowed);
        auto cancellation = co_await get_cancellation_token();
        cancellation.enable_propagation();
        Operation result{};
        try { result = co_await operation.StartAsync(manager, point); }
        catch (hresult_canceled const&) { result = Operation::None; }
        auto completed = make_self<DropCompletedEventArgs>();
        completed->original.set(element);
        completed->result = result;
        using Done = winrt::Windows::Foundation::TypedEventHandler<Visual, Xaml::DropCompletedEventArgs>;
        raise<Done>(L"Microsoft.UI.Xaml.UIElement.DropCompleted", element, completed.as<Xaml::DropCompletedEventArgs>());
        co_return result;
    }
#elif defined(WINUI_XAML_FROM_BRINGINTOVIEW)
    void UIElement::StartBringIntoView() { StartBringIntoView(nullptr); }

    void UIElement::StartBringIntoView(Xaml::BringIntoViewOptions const& options)
    {
        tracking.check_thread();
        if (!XamlRoot()) return;
        auto data = make_self<BringIntoViewRequestedEventArgs>();
        data->original.set(self());
        data->target.set(self());
        auto region = options ? options.TargetRect() : nullptr;
        if (options)
        {
            data->horizontal = options.HorizontalAlignmentRatio();
            data->vertical = options.VerticalAlignmentRatio();
            data->x = options.HorizontalOffset();
            data->y = options.VerticalOffset();
            data->animate = options.AnimationDesired();
        }
        auto dispatch = [target = make_weak(self()), expected = make_weak(XamlRoot()), args = data.as<Request>(), region]
        {
            auto source = target.get();
            if (!source || !source.XamlRoot() || source.XamlRoot() != expected.get()) return;
            auto size = source.RenderSize();
            args.TargetRect(region ? region.Value() : Rect{ 0, 0, size.Width, size.Height });
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Visual, Request>;
            mux::runtime::bubble(source, [&](UIElement& item)
            {
                if (!args.Handled()) item.overridable().OnBringIntoViewRequested(args);
                item.raise<Handler>(L"Microsoft.UI.Xaml.UIElement.BringIntoViewRequested", item.self(), args);
            });
        };
        if (auto queue = DispatcherQueue(); !queue || !queue.TryEnqueue(dispatch)) dispatch();
    }
#elif defined(WINUI_XAML_FROM_BRUSHSUBSCRIPTION)
    UIElement::~UIElement() = default;

    void UIElement::replaced(Property const& key, Object const&, Object const& next)
    {
        brushes.erase(&key);
        if (key.excludedFromVisualTree || !next) return;
        if (auto brush = next.try_as<Media::Brush>())
        {
            auto entry = std::make_shared<BrushSubscription>();
            entry->owner = get_weak();
            entry->observe(brush);
            brushes.emplace(&key, std::move(entry));
        }
    }
#elif defined(WINUI_XAML_FROM_INPUT)
    UIElement::TabChildren UIElement::GetChildrenInTabFocusOrder()
    {
        tracking.check_thread();
        auto list = children();
        if (list.empty()) return nullptr;
        std::vector<Xaml::DependencyObject> items(list.begin(), list.end());
        return single_threaded_vector<Xaml::DependencyObject>(std::move(items));
    }

    bool UIElement::Focus(Xaml::FocusState const& state)
    {
        return host() && state != Xaml::FocusState::Unfocused && host()->focus(self(), state);
    }

    void UIElement::set_focus(Xaml::FocusState state, bool notify, guid correlation)
    {
        update(FocusStateDescriptor, Source::Inherited, box_value(state));
        if (notify) notify_focus(state != Xaml::FocusState::Unfocused, correlation);
    }

    void UIElement::notify_focus(bool got, guid correlation)
    {
        if (got && peer.get()) peer.get().RaiseAutomationEvent(Automation::Peers::AutomationEvents::AutomationFocusChanged);
        auto args = make_self<RoutedEventArgs>();
        args->original.set(self());
        auto value = args.as<Xaml::RoutedEventArgs>();
        auto dispatch = [source = self(), value, got, correlation]
        {
            mux::runtime::bubble(source, [&](UIElement& target)
            {
                if (got) target.dispatch_GotFocus(value);
                else target.dispatch_LostFocus(value);
            });
            mux::runtime::focus_changed(source, got, correlation);
        };
        if (auto owner = host(); owner && owner->composition)
            DispatcherQueue().TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, dispatch);
        else dispatch();
    }

    void UIElement::AddHandler(Xaml::RoutedEvent const& id, Object const& handler, bool too)
    {
        if (!id || !handler) throw hresult_invalid_argument();
        auto event = get_self<RoutedEvent>(id);
        auto token = event->add(*this, event->name, handler, too);
        handlers.emplace(token.value, std::pair{ event->name, get_abi(handler) });
    }

    void UIElement::RemoveHandler(Xaml::RoutedEvent const& id, Object const& handler)
    {
        if (!id) throw hresult_invalid_argument();
        auto name = get_self<RoutedEvent>(id)->name;
        for (auto it = handlers.begin(); it != handlers.end(); ++it)
            if (it->second.first == name && it->second.second == get_abi(handler))
            {
                RemoveEvent(name, event_token{ it->first });
                handlers.erase(it);
                return;
            }
    }

    mux::runtime::accelerators::List UIElement::KeyboardAccelerators()
    {
        tracking.check_thread();
        return mux::runtime::accelerators::collection(self());
    }

    void UIElement::TryInvokeKeyboardAccelerator(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        mux::runtime::accelerators::try_invoke(self(), args);
    }

    void UIElement::OnKeyboardAcceleratorInvoked(Input::KeyboardAcceleratorInvokedEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        // Leave Handled unchanged so the accelerator can invoke the automation peer.
    }

    void UIElement::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        mux::runtime::accelerators::on_process(self(), args);
    }

    void UIElement::dispatch_key(Input::KeyRoutedEventArgs const& e, bool down, bool preview)
    {
        if (preview)
        {
            if (down) dispatch_PreviewKeyDown(e);
            else dispatch_PreviewKeyUp(e);
        }
        else if (down) dispatch_KeyDown(e);
        else dispatch_KeyUp(e);
    }

    void UIElement::dispatch_pointer(Input::PointerRoutedEventArgs const& e, PointerAction action)
    {
        switch (action)
        {
        case PointerAction::Enter: dispatch_PointerEntered(e); break;
        case PointerAction::Exit: dispatch_PointerExited(e); break;
        case PointerAction::Down: dispatch_PointerPressed(e); break;
        case PointerAction::Move: dispatch_PointerMoved(e); break;
        case PointerAction::Up: dispatch_PointerReleased(e); break;
        case PointerAction::Cancel: dispatch_PointerCanceled(e); break;
        case PointerAction::Wheel: dispatch_PointerWheelChanged(e); break;
        case PointerAction::Lost: dispatch_PointerCaptureLost(e); break;
        }
    }
#elif defined(WINUI_XAML_FROM_INTERACTIONS)
    UIElement::InteractionVector UIElement::Interactions()
    {
        tracking.check_thread();
        if (!interactions.get()) interactions.set(make<mux::runtime::ObjectVector<Xaml::InteractionBase>>());
        return interactions.get();
    }

    UIElement::InteractionList UIElement::interaction_handlers(Xaml::RoutedEvent const& id)
    {
        // A supported event is delivered to the whole collection instead of
        // the regular class and instance handlers. Pin the route for reentry.
        if (auto list = interactions.get())
        {
            auto snapshot = list.GetView();
            for (auto const& item : snapshot)
            {
                uint32_t index{};
                if (auto events = item.GetSupportedEvents(); events && events.IndexOf(id, index)) return snapshot;
            }
        }
        return nullptr;
    }
#elif defined(WINUI_XAML_FROM_MANIPULATION)
    bool UIElement::TryStartDirectManipulation(Input::Pointer const& value)
    {
        return mux::runtime::try_start(value);
    }

    bool UIElement::CancelDirectManipulations()
    {
        tracking.check_thread();
        return mux::runtime::cancel(self());
    }

    void UIElement::RegisterAsScrollPort(Xaml::UIElement const& element)
    {
        mux::runtime::register_scroll_port(element);
    }
#elif defined(WINUI_XAML_FROM_POINTERINPUT)
    void UIElement::ProtectedCursor(UI::Input::InputCursor const& value)
    {
        cursor = value;
        if (auto owner = host())
            for (auto& [id, state] : owner->pointers)
                if (state->over.get() == self()) owner->cursor(cursor);
    }

    bool UIElement::CapturePointer(Input::Pointer const& value)
    {
        return host() && host()->capture(self(), value);
    }

    void UIElement::ReleasePointerCapture(Input::Pointer const& value)
    {
        if (host() && value) host()->release_capture(self(), value);
    }

    void UIElement::ReleasePointerCaptures()
    {
        if (host()) host()->release_capture(self());
    }
#elif defined(WINUI_XAML_FROM_UIELEMENTLAYOUT_1)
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
#elif defined(WINUI_XAML_FROM_UIELEMENTLAYOUT_2)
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
#elif defined(WINUI_XAML_FROM_UIELEMENTLAYOUT_3)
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
#elif defined(WINUI_XAML_FROM_UIELEMENTLAYOUT_4)
    winrt::Windows::Foundation::Numerics::float2 UIElement::ActualSize()
    {
        if (detached)
            if (auto element = self().try_as<Xaml::FrameworkElement>())
                return { float(element.ActualWidth()), float(element.ActualHeight()) };
        return { bounds.Width, bounds.Height };
    }
#elif defined(WINUI_XAML_FROM_HOST)
    void UIElement::draw(Surface& surface, double alpha)
    {
        if (mux::runtime::markup::rendering_suspended(*this)) return;
        if (Visibility() != Xaml::Visibility::Visible)
        {
            if (compositionState && compositionState->visible && compositionState->hide && compositionVisual && surface.container)
            {
                if (auto previous = compositionVisual.Parent()) previous.Children().Remove(compositionVisual);
                surface.container.Children().InsertAtTop(compositionVisual);
                compositionState->present(self(), false);
            }
            else if (compositionState) compositionState->visible = false;
            return;
        }
        Rect r{ 0, 0, bounds.Width, bounds.Height };
        auto previous = surface.transform;
        auto previousClip = surface.clip;
        auto container = surface.container;
        auto x = surface.originX, y = surface.originY;
        if (container)
        {
            GetVisualInternal();
            try { sync_visual(true); }
            catch (winrt::hresult_error const& error)
            {
                if (error.code() != RO_E_CLOSED) throw;
                // A cached visual may have closed before the element was drawn in an overlay.
                compositionVisual = nullptr;
                presented.reset();
                GetVisualInternal();
                sync_visual(true);
            }
            apply_lights();
            compositionVisual.Children().RemoveAll();
            if (auto old = compositionVisual.Parent()) old.Children().Remove(compositionVisual);
            if (!compositionState || !compositionState->redirected()) container.Children().InsertAtTop(compositionVisual);
            surface.container = compositionVisual;
            surface.originX = r.X;
            surface.originY = r.Y;
        }
        else
        {
            alpha *= Opacity();
            surface.transform = world_transform();
            if (auto clip = local_clip())
            {
                auto m = surface.transform;
                auto a = m.TransformPoint({ clip->X, clip->Y });
                auto b = m.TransformPoint({ clip->X + clip->Width, clip->Y + clip->Height });
                auto c = m.TransformPoint({ clip->X + clip->Width, clip->Y });
                auto d = m.TransformPoint({ clip->X, clip->Y + clip->Height });
                auto left = std::min({ a.x, b.x, c.x, d.x }), top = std::min({ a.y, b.y, c.y, d.y });
                auto right = std::max({ a.x, b.x, c.x, d.x }), bottom = std::max({ a.y, b.y, c.y, d.y });
                if (previousClip)
                {
                    left = std::max(left, previousClip->X);
                    top = std::max(top, previousClip->Y);
                    right = std::min(right, previousClip->X + previousClip->Width);
                    bottom = std::min(bottom, previousClip->Y + previousClip->Height);
                }
                surface.clip = Rect{ left, top, std::max(0.f, right - left), std::max(0.f, bottom - top) };
            }
        }
        draw_shadow(*this, surface, alpha);
        {
            Media::implementation::ImageBrush::PaintScope scope(*this);
            paint(surface, r, alpha);
        }
        for (auto& child : stacking_order()) node(child).draw(surface, alpha);
        if (compositionState && surface.container)
        {
            if (!compositionState->overlays.empty()) compositionState->draw_transitions(surface, alpha);
            if (auto child = compositionState->child)
            {
                if (auto owner = child.Parent()) owner.Children().Remove(child);
                surface.container.Children().InsertAtTop(child);
            }
            compositionState->present(self(), true);
        }
        surface.transform = previous;
        surface.clip = previousClip;
        surface.container = container;
        surface.originX = x;
        surface.originY = y;
    }

    UIElement::Visual UIElement::hit(float x, float y)
    {
        if (Visibility() != Xaml::Visibility::Visible || !IsHitTestVisible() || !enabled()) return nullptr;
        auto inverse = world_transform();
        if (!inverse.Invert()) return nullptr;
        auto point = inverse.TransformPoint({ x, y });
        if (auto clip = local_clip())
            if (point.x < clip->X || point.y < clip->Y || point.x >= clip->X + clip->Width ||
                point.y >= clip->Y + clip->Height) return nullptr;
        if (auto glyphs = self().try_as<Documents::Glyphs>())
            return winrt::get_self<Documents::implementation::Glyphs>(glyphs)->contains(point.x, point.y) ? self() : nullptr;
        if (point.x < 0 || point.y < 0 || point.x >= bounds.Width || point.y >= bounds.Height) return nullptr;
        auto list = stacking_order();
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            if (auto found = node(*it).hit(x, y)) return found;
        if (auto shape = self().try_as<Shapes::Shape>())
            if (!winrt::get_self<Shapes::implementation::Shape>(shape)->contains(point.x, point.y)) return nullptr;
        return self();
    }
#else
#include "xaml/Microsoft.UI.Xaml.Media/PlaneProjection/ProjectionMatrix.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml.Internal/LayoutTransitionElementUtilities/Transitions.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"
#include "xaml/hosting/Host.h"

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

    UIElement::Visual UIElement::self() { return get_strong().as<Visual>(); }

    UIElement& UIElement::node(Visual const& value) { return *get_self<UIElement>(value); }

    UIElement::Visuals UIElement::children() { return {}; }

    void UIElement::context_changed() {}

    void UIElement::changing_root(bool) {}

    void UIElement::loaded(bool, bool) {}

    void UIElement::prepare() {}

    void UIElement::paint(Surface&, Rect const&, double) {}

    UIElement::Size UIElement::measure_core(Size size) { return {}; }

    void UIElement::arrange_core(Rect const&) {}

    UIElement::Peer UIElement::create_peer() { return overridable().OnCreateAutomationPeer(); }

    UIElement::Peer UIElement::OnCreateAutomationPeer() { return nullptr; }

    bool UIElement::enabled() { return true; }

    void UIElement::invoke() {}

    Input::ManipulationModes UIElement::DefaultManipulationMode() { return Input::ManipulationModes::System; }

    double UIElement::DefaultOpacity() { return 1; }

    bool UIElement::DefaultIsHitTestVisible() { return true; }

    bool UIElement::DefaultIsTapEnabled() { return true; }

    bool UIElement::DefaultIsDoubleTapEnabled() { return true; }

    bool UIElement::DefaultIsRightTapEnabled() { return true; }

    bool UIElement::DefaultIsHoldingEnabled() { return true; }

    void UIElement::InvalidateArrange() { InvalidateMeasure(); }

    UIElement::Size UIElement::DesiredSize() { return desired; }

    UIElement::Size UIElement::RenderSize() { return { bounds.Width, bounds.Height }; }

    winrt::Windows::Foundation::Numerics::float3 UIElement::ActualOffset() { return { bounds.X, bounds.Y, 0 }; }

    Xaml::XamlRoot UIElement::XamlRoot() { return root.get(); }

    UIElement::Vector UIElement::Translation() { return translation; }

    void UIElement::Translation(Vector const& value)
    {
        if (translation == value) return;
        translation = value;
        visual_changed(L"Microsoft.UI.Xaml.UIElement.TranslationChanged");
    }

    float UIElement::Rotation() { return rotation; }

    void UIElement::Rotation(float value)
    {
        if (rotation == value) return;
        rotation = value;
        visual_changed(L"Microsoft.UI.Xaml.UIElement.RotationChanged");
    }

    UIElement::Vector UIElement::Scale() { return scale; }

    void UIElement::Scale(Vector const& value)
    {
        if (scale == value) return;
        scale = value;
        visual_changed(L"Microsoft.UI.Xaml.UIElement.ScaleChanged");
    }

    UIElement::Vector UIElement::RotationAxis() { return rotationAxis; }

    void UIElement::RotationAxis(Vector const& value)
    {
        if (rotationAxis == value) return;
        rotationAxis = value;
        visual_changed(L"Microsoft.UI.Xaml.UIElement.RotationAxisChanged");
    }

    UIElement::Vector UIElement::CenterPoint() { return centerPoint; }

    void UIElement::CenterPoint(Vector const& value)
    {
        if (centerPoint == value) return;
        centerPoint = value;
        visual_changed(L"Microsoft.UI.Xaml.UIElement.CenterPointChanged");
    }

    UIElement::Matrix UIElement::TransformMatrix() { return transformMatrix; }

    void UIElement::TransformMatrix(Matrix const& value)
    {
        if (transformMatrix == value) return;
        transformMatrix = value;
        visual_changed(L"Microsoft.UI.Xaml.UIElement.TransformMatrixChanged");
    }

    Xaml::ScalarTransition UIElement::OpacityTransition() { return opacityTransition; }

    void UIElement::OpacityTransition(Xaml::ScalarTransition const& value) { opacityTransition = value; }

    Xaml::ScalarTransition UIElement::RotationTransition() { return rotationTransition; }

    void UIElement::RotationTransition(Xaml::ScalarTransition const& value) { rotationTransition = value; }

    Xaml::Vector3Transition UIElement::TranslationTransition() { return translationTransition; }

    void UIElement::TranslationTransition(Xaml::Vector3Transition const& value) { translationTransition = value; }

    Xaml::Vector3Transition UIElement::ScaleTransition() { return scaleTransition; }

    void UIElement::ScaleTransition(Xaml::Vector3Transition const& value) { scaleTransition = value; }

    void UIElement::OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const&) {}

    void UIElement::OnDisconnectVisualChildren() {}

    void UIElement::disconnect_visual_children() { overridable().OnDisconnectVisualChildren(); }

    winrt::Windows::Foundation::Collections::IIterable<UIElement::Points> UIElement::FindSubElementsForTouchTargeting(
            winrt::Windows::Foundation::Point const&, Rect const&) { return nullptr; }

    UIElement::TabChildren UIElement::tab_children() { return overridable().GetChildrenInTabFocusOrder(); }

    int32_t UIElement::DefaultTabIndex() { return INT32_MAX; }

    UI::Input::InputCursor UIElement::ProtectedCursor() { return cursor; }

    UIElement::Visual UIElement::visual_parent() const { return association.get().try_as<Visual>(); }
}
#endif

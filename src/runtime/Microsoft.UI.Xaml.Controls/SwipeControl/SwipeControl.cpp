// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SwipeControl/SwipeControl.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SwipeControl/SwipeItem.mux.h"
#include "runtime/Microsoft.UI.Private.Controls/SwipeTestHooks/SwipeTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace interactions = UI::Composition::Interactions;
    using Hooks = UI::Private::Controls::implementation::SwipeTestHooks;
    using Preview = Hosting::ElementCompositionPreview;
    using Position = winrt::Windows::Foundation::Numerics::float3;
    static thread_local weak_ref<SwipeControl> lastInteracted;

    SwipeControl::SwipeControl()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::SwipeControl>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(BackgroundDescriptor, Media::SolidColorBrush(winrt::Windows::UI::Color{ 0, 255, 255, 255 }));
    }

    SwipeControl::~SwipeControl()
    {
        detach_dismissal();
        release_tracker();
    }

    Controls::SwipeControl SwipeControl::GetLastInteractedWithSwipeControl()
    {
        if (auto last = lastInteracted.get()) return last.as<Controls::SwipeControl>();
        return nullptr;
    }

    SwipeControl::Visual SwipeControl::default_content()
    {
        if (auto existing = visual.get()) return existing;
        Controls::Grid grid, actions, content, eater;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        grid.Name(L"RootGrid");
        actions.Name(L"SwipeContentRoot");
        content.Name(L"ContentRoot");
        eater.Name(L"InputEater");
        Controls::StackPanel stack;
        stack.Name(L"SwipeContentStackPanel");
        actions.Children().Append(stack);
        Controls::ContentPresenter presenter;
        presenter.Name(L"ContentPresenter");
        presenter.HorizontalContentAlignment(Xaml::HorizontalAlignment::Stretch);
        presenter.VerticalContentAlignment(Xaml::VerticalAlignment::Stretch);
        Automation::AutomationProperties::SetAccessibilityView(presenter, Automation::Peers::AccessibilityView::Raw);
        template_binding(presenter, Controls::ContentPresenter::BackgroundProperty(), BackgroundProperty());
        template_binding(presenter, Controls::ContentPresenter::BorderBrushProperty(), BorderBrushProperty());
        template_binding(presenter, Controls::ContentPresenter::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(presenter, Controls::ContentPresenter::CornerRadiusProperty(), CornerRadiusProperty());
        template_binding(presenter, Controls::ContentPresenter::PaddingProperty(), PaddingProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTransitionsProperty(), ContentTransitionsProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        content.Children().Append(presenter);
        content.Children().Append(eater);
        grid.Children().Append(actions);
        grid.Children().Append(content);
        return grid;
    }

    void SwipeControl::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"SwipeControl", L"OnApplyTemplate");
        validate_orientation(true);
        detach_dismissal();
        release_tracker();
        clear_content();
        update_open(false);
        update_idle(true);
        panelSize.revoke();
        tapped.revoke();
        if (loadedToken.value) Loaded(loadedToken);
        if (sizeToken.value) SizeChanged(sizeToken);
        if (pointer.value) RemoveEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed", pointer);

        auto grid = GetTemplateChild(L"RootGrid").try_as<Controls::Grid>();
        if (!grid) grid = visual.get().try_as<Controls::Grid>();
        auto content = GetTemplateChild(L"ContentRoot").try_as<Controls::Grid>();
        if (!grid || !content) return;
        auto actions = GetTemplateChild(L"SwipeContentRoot").try_as<Controls::Grid>();
        if (!actions)
        {
            actions = Controls::Grid();
            actions.Name(L"SwipeContentRoot");
            grid.Children().InsertAt(0, actions);
        }
        auto stack = GetTemplateChild(L"SwipeContentStackPanel").try_as<Controls::StackPanel>();
        if (!stack)
        {
            stack = Controls::StackPanel();
            stack.Name(L"SwipeContentStackPanel");
            actions.Children().Append(stack);
        }
        stack.Orientation(horizontal ? Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
        foreground = content;
        background = actions;
        panel = stack;
        auto clip = Media::RectangleGeometry();
        actions.Clip(clip);
        revealClip.set(clip);
        resize();

        auto weak = get_weak();
        loadedToken = Loaded([weak](auto const&, auto const&)
        {
            if (auto control = weak.get()) control->initialize_tracker();
        });
        sizeToken = SizeChanged([weak](auto const&, auto const&)
        {
            if (auto control = weak.get()) control->resize();
        });
        panelSize = stack.SizeChanged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto control = weak.get()) control->configure_resting_values();
        });
        pointer = AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed",
            Input::PointerEventHandler([weak](auto const&, auto const& args)
            {
                if (auto control = weak.get()) control->pressed(args);
            }), true);
        inputEater = GetTemplateChild(L"InputEater").try_as<Controls::Grid>();
        if (auto eater = inputEater.get())
        {
            // Transparent panels participate in hit testing. Let the content
            // receive input until an open action needs a dismissal target.
            node(eater).update(IsHitTestVisibleDescriptor, Source::Template, box_value(false));
            tapped = eater.Tapped(auto_revoke, [weak](auto const&, auto const& args)
            {
                if (auto control = weak.get(); control && control->open)
                {
                    control->dismiss();
                    args.Handled(true);
                }
            });
        }
        if (IsLoaded()) initialize_tracker();
    }

    SwipeControl::Size SwipeControl::MeasureOverride(Size const& available)
    {
        mux::runtime::trace_control(*this, L"SwipeControl", L"MeasureOverride");
        // Fill the list item's slot even when its content alignment isn't Stretch.
        auto desiredSize = ContentControl::MeasureOverride(available);
        if (std::isfinite(available.Width)) desiredSize.Width = available.Width;
        if (std::isfinite(available.Height)) desiredSize.Height = available.Height;
        return desiredSize;
    }

    void SwipeControl::changing_root(bool connected)
    {
        ContentControl::changing_root(connected);
        if (connected) return;
        detach_dismissal();
        release_tracker();
        clear_content();
        update_open(false);
        update_idle(true);
        if (lastInteracted.get().get() == this)
        {
            lastInteracted = {};
            Hooks::last(nullptr, nullptr);
        }
    }

    SwipeControl::Items SwipeControl::collection(Side value)
    {
        switch (value)
        {
        case Side::Left: return LeftItems();
        case Side::Right: return RightItems();
        case Side::Top: return TopItems();
        case Side::Bottom: return BottomItems();
        default: return nullptr;
        }
    }

    bool SwipeControl::has_items(Side value)
    {
        auto items = collection(value);
        return items && items.Size() != 0;
    }

    void SwipeControl::validate_orientation(bool initializeAxis)
    {
        bool x = has_items(Side::Left) || has_items(Side::Right);
        bool y = has_items(Side::Top) || has_items(Side::Bottom);
        if (initializeAxis) horizontal = x || !y;
        if (x && y)
            throw hresult_invalid_argument(L"SwipeControl can't have both horizontal items and vertical items set at the same time.");
        if (applied && horizontal && y)
            throw hresult_invalid_argument(L"This SwipeControl is horizontal and can not have vertical items.");
        if (applied && !horizontal && x)
            throw hresult_invalid_argument(L"This SwipeControl is vertical and can not have horizontal items.");
    }

    void SwipeControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"SwipeControl", L"OnPropertyChanged", true, key.name);
        ContentControl::replaced(key, old, next);
        Side value = &key == &LeftItemsDescriptor ? Side::Left : &key == &RightItemsDescriptor ? Side::Right :
            &key == &TopItemsDescriptor ? Side::Top : &key == &BottomItemsDescriptor ? Side::Bottom : Side::None;
        if (value == Side::None) return;
        auto& revoker = collections[int(value)];
        revoker.revoke();
        if (auto items = next.try_as<Observable>())
            revoker = items.VectorChanged(auto_revoke, [weak = get_weak(), value](auto const&, auto const&)
            {
                if (auto control = weak.get()) control->items_changed(value);
            });
        items_changed(value);
    }

    void SwipeControl::items_changed(Side value)
    {
        validate_orientation(false);
        if (!tracker) return;
        tracker.Properties().InsertBoolean(availability[int(value)], has_items(value));
        if (side != value) return;
        if (has_items(value)) update_content(value);
        else
        {
            tracker.TryUpdatePosition({});
            update_open(false);
            clear_content();
        }
    }

    void SwipeControl::resize()
    {
        Media::RectangleGeometry geometry;
        geometry.Rect({ 0, 0, float(ActualWidth()), float(ActualHeight()) });
        Clip(geometry);
        auto stack = panel.get();
        auto items = current.get();
        if (!stack || !items) return;
        for (auto const& child : stack.Children())
        {
            auto button = child.try_as<Controls::AppBarButton>();
            if (!button) continue;
            if (horizontal || items.Mode() == SwipeMode::Execute) button.Height(ActualHeight());
            if (!horizontal || items.Mode() == SwipeMode::Execute) button.Width(ActualWidth());
        }
        if (tracker && open && idle) update_offset(horizontal ? tracker.Position().x : tracker.Position().y);
    }

    void SwipeControl::clear_content()
    {
        if (auto stack = panel.get())
        {
            stack.Background(nullptr);
            stack.Children().Clear();
        }
        if (auto actions = background.get()) actions.Background(nullptr);
        if (auto clip = revealClip.get()) clip.Rect({});
        if (auto actions = background.get()) node(actions).sync_visual();
        current = {};
        side = Side::None;
        reached = false;
    }

    void SwipeControl::update_content(Side value)
    {
        auto items = collection(value);
        auto stack = panel.get();
        if (!items || !items.Size() || !stack) return;
        side = value;
        current = items;
        stack.Children().Clear();
        bool executing = items.Mode() == SwipeMode::Execute;
        using Horizontal = Xaml::HorizontalAlignment;
        using Vertical = Xaml::VerticalAlignment;
        stack.HorizontalAlignment(!horizontal ? Horizontal::Center : executing ? Horizontal::Stretch :
            near_side() ? Horizontal::Left : Horizontal::Right);
        stack.VerticalAlignment(horizontal ? Vertical::Center : executing ? Vertical::Stretch :
            near_side() ? Vertical::Top : Vertical::Bottom);

        auto style = resource(L"SwipeItemStyle").value_or(nullptr).try_as<Xaml::Style>();
        for (auto const& item : items)
        {
            auto button = get_self<SwipeItem>(item)->GenerateControl(style);
            if (horizontal || executing) button.Height(ActualHeight());
            if (!horizontal || executing) button.Width(ActualWidth());
            stack.Children().Append(button);
        }
        auto target = Preview::GetElementVisual(stack);
        target.StopAnimation(L"Translation");
        target.Properties().InsertVector3(L"Translation", {});
        if (executing)
        {
            execute.SetBooleanParameter(L"isNearContent", near_side());
            target.StartAnimation(L"Translation", execute);
        }
        update_colors();
    }

    void SwipeControl::update_colors()
    {
        auto actions = background.get();
        auto stack = panel.get();
        auto items = current.get();
        if (!stack || !actions || !items || !items.Size()) return;
        auto brush = [&](hstring const& name)
        {
            return resource(name).value_or(nullptr).try_as<Media::Brush>();
        };
        auto buttons = stack.Children();
        if (items.Mode() == SwipeMode::Execute)
        {
            auto item = items.GetAt(0);
            stack.Background(item.Background() ? item.Background() : brush(reached ?
                L"SwipeItemPostThresholdExecuteBackground" : L"SwipeItemPreThresholdExecuteBackground"));
            actions.Background(nullptr);
            if (buttons.Size())
            {
                auto button = buttons.GetAt(0).as<Controls::AppBarButton>();
                button.Foreground(item.Foreground() ? item.Foreground() : brush(reached ?
                    L"SwipeItemPostThresholdExecuteForeground" : L"SwipeItemPreThresholdExecuteForeground"));
                button.Background(Media::SolidColorBrush(winrt::Windows::UI::Color{ 0, 255, 255, 255 }));
            }
        }
        else
        {
            auto fill = brush(L"SwipeItemBackground");
            auto text = brush(L"SwipeItemForeground");
            for (uint32_t index = 0; index < std::min(items.Size(), buttons.Size()); ++index)
            {
                auto button = buttons.GetAt(index).as<Controls::AppBarButton>();
                auto item = items.GetAt(index);
                if (!item.Background() && fill) button.Background(fill);
                if (!item.Foreground() && text) button.Foreground(text);
            }
            auto edge = items.GetAt(near_side() ? items.Size() - 1 : 0).Background();
            actions.Background(edge ? edge : fill);
            stack.Background(nullptr);
        }
    }

    struct SwipeControl::Interaction : implements<Interaction, interactions::IInteractionTrackerOwner>
    {
        explicit Interaction(weak_ref<SwipeControl> const& source) : owner(source) {}
        weak_ref<SwipeControl> owner;

        void ValuesChanged(Tracker const& sender, interactions::InteractionTrackerValuesChangedArgs const& args)
        {
            if (auto control = owner.get(); control && control->tracker == sender)
                control->update_offset(control->horizontal ? args.Position().x : args.Position().y);
        }

        void InteractingStateEntered(Tracker const& sender, interactions::InteractionTrackerInteractingStateEnteredArgs const&)
        {
            auto control = owner.get();
            if (!control || control->tracker != sender) return;
            control->interacting = true;
            control->closing = control->opening = false;
            if (!control->open)
            {
                control->blockNear = control->blockFar = false;
                sender.Properties().InsertBoolean(L"blockNearContent", false);
                sender.Properties().InsertBoolean(L"blockFarContent", false);
            }
            control->update_idle(false);
        }

        void CustomAnimationStateEntered(Tracker const& sender, interactions::InteractionTrackerCustomAnimationStateEnteredArgs const&)
        {
            if (auto control = owner.get(); control && control->tracker == sender)
            {
                control->interacting = true;
                control->update_idle(false);
            }
        }

        void InertiaStateEntered(Tracker const& sender, interactions::InteractionTrackerInertiaStateEnteredArgs const& args)
        {
            auto control = owner.get();
            if (!control || control->tracker != sender) return;
            control->interacting = false;
            control->update_idle(false);
            auto modified = args.ModifiedRestingPosition();
            auto resting = modified ? modified.Value() : args.NaturalRestingPosition();
            auto value = control->horizontal ? resting.x : resting.y;
            auto start = control->horizontal ? sender.Position().x : sender.Position().y;
            // A flick through zero must never open the opposite side.
            if (start * value < 0 || control->side == Side::None)
            {
                sender.TryUpdatePosition({});
                return;
            }
            if (value != 0)
            {
                control->blockNear = !control->near_side();
                control->blockFar = control->near_side();
                sender.Properties().InsertBoolean(L"blockNearContent", control->blockNear);
                sender.Properties().InsertBoolean(L"blockFarContent", control->blockFar);
            }
            control->update_open(value != 0);
        }

        void IdleStateEntered(Tracker const& sender, interactions::InteractionTrackerIdleStateEnteredArgs const&)
        {
            if (auto control = owner.get(); control && control->tracker == sender) control->settle();
        }

        void RequestIgnored(Tracker const& sender, interactions::InteractionTrackerRequestIgnoredArgs const&)
        {
            if (auto control = owner.get(); control && control->tracker == sender) control->closing = false;
        }
    };

    void SwipeControl::initialize_tracker()
    {
        if (tracker || !IsLoaded()) return;
        auto content = foreground.get();
        auto stack = panel.get();
        if (!stack || !content) return;
        auto element = self();
        auto parent = visual_parent();
        for (int i = 0; parent && i < 5; ++i, parent = node(parent).visual_parent())
        {
            if (parent.try_as<Primitives::ListViewItemPresenter>())
            {
                element = parent;
                break;
            }
        }
        auto target = Preview::GetElementVisual(element);
        auto compositor = target.Compositor();
        input = InteractionSource::Create(target);
        input.IsPositionXRailsEnabled(horizontal);
        input.IsPositionYRailsEnabled(!horizontal);
        input.ManipulationRedirectionMode(interactions::VisualInteractionSourceRedirectionMode::CapableTouchpadOnly);
        using Mode = interactions::InteractionSourceMode;
        input.PositionXSourceMode(horizontal ? Mode::EnabledWithInertia : Mode::Disabled);
        input.PositionYSourceMode(horizontal ? Mode::Disabled : Mode::EnabledWithInertia);
        if (horizontal) input.PositionXChainingMode(interactions::InteractionChainingMode::Never);
        else input.PositionYChainingMode(interactions::InteractionChainingMode::Never);

        owner = make<Interaction>(get_weak());
        tracker = Tracker::CreateWithOwner(compositor, owner);
        tracker.InteractionSources().Add(input);
        auto properties = tracker.Properties();
        for (auto name : { L"isFarOpen", L"isNearOpen", L"blockNearContent", L"blockFarContent" })
            properties.InsertBoolean(name, false);
        for (auto value : sides) properties.InsertBoolean(availability[int(value)], has_items(value));
        properties.InsertVector3(L"settled", {});
        tracker.MaxPosition({ INFINITY, INFINITY, 0 });
        tracker.MinPosition({ -INFINITY, -INFINITY, 0 });

        // Keep the live gesture on the compositor. At rest the XAML translation
        // becomes part of LayoutOffset so hit testing agrees with the visual.
        Preview::SetIsTranslationEnabled(content, true);
        Preview::SetIsTranslationEnabled(stack, true);
        swipe = compositor.CreateExpressionAnimation(
            L"(isHorizontal ? Vector3("
            L"tracker.isFarOpen || tracker.blockNearContent ? Clamp(-tracker.Position.X, -this.Target.Size.X, 0) : "
            L"tracker.isNearOpen || tracker.blockFarContent ? Clamp(-tracker.Position.X, 0, this.Target.Size.X) : "
            L"Clamp(-tracker.Position.X, tracker.hasRightContent ? -10000 : 0, tracker.hasLeftContent ? 10000 : 0), 0, 0) : "
            L"Vector3(0, tracker.isFarOpen || tracker.blockNearContent ? Clamp(-tracker.Position.Y, -this.Target.Size.Y, 0) : "
            L"tracker.isNearOpen || tracker.blockFarContent ? Clamp(-tracker.Position.Y, 0, this.Target.Size.Y) : "
            L"Clamp(-tracker.Position.Y, tracker.hasBottomContent ? -10000 : 0, tracker.hasTopContent ? 10000 : 0), 0)) - tracker.settled");
        swipe.SetReferenceParameter(L"tracker", tracker);
        swipe.SetBooleanParameter(L"isHorizontal", horizontal);
        auto front = Preview::GetElementVisual(content);
        front.StartAnimation(L"Translation", swipe);
        execute = compositor.CreateExpressionAnimation(
            L"((foregroundVisual.Translation + tracker.settled) * 0.5) + (isHorizontal ? "
            L"Vector3((isNearContent ? -0.5 : 0.5) * this.Target.Size.X, 0, 0) : "
            L"Vector3(0, (isNearContent ? -0.5 : 0.5) * this.Target.Size.Y, 0))");
        execute.SetReferenceParameter(L"tracker", tracker);
        execute.SetReferenceParameter(L"foregroundVisual", front);
        execute.SetBooleanParameter(L"isHorizontal", horizontal);
        configure_resting_values();
    }

    void SwipeControl::release_tracker() noexcept
    {
        if (owner) get_self<Interaction>(owner)->owner = {};
        try
        {
            if (tracker)
            {
                tracker.InteractionSources().RemoveAll();
                for (auto const& part : { foreground.get().try_as<Visual>(), panel.get().try_as<Visual>() })
                {
                    if (!part) continue;
                    auto target = Preview::GetElementVisual(part);
                    target.StopAnimation(L"Translation");
                    target.Properties().InsertVector3(L"Translation", {});
                    Preview::SetIsTranslationEnabled(part, false);
                }
                if (auto content = foreground.get()) content.Translation({});
            }
        }
        catch (hresult_error const&) { /* The compositor can close before the template. */ }
        owner = nullptr;
        input = nullptr;
        tracker = nullptr;
        swipe = nullptr;
        execute = nullptr;
        opening = closing = interacting = blockNear = blockFar = false;
    }

    void SwipeControl::configure_resting_values()
    {
        auto stack = panel.get();
        if (!tracker || !stack) return;
        float size = float(horizontal ? stack.ActualWidth() : stack.ActualHeight());
        if (size > 0)
        {
            tracker.MinPosition({ -size, -size, 0 });
            tracker.MaxPosition({ size, size, 0 });
        }
        auto compositor = tracker.Compositor();
        auto modifiers = single_threaded_vector<interactions::InteractionTrackerInertiaModifier>();
        auto append = [&](hstring const& condition, hstring const& value)
        {
            auto test = compositor.CreateExpressionAnimation(condition);
            test.SetScalarParameter(L"contentSize", size);
            test.SetScalarParameter(L"maxThreshold", threshold);
            auto point = compositor.CreateExpressionAnimation(value);
            point.SetScalarParameter(L"contentSize", size);
            auto modifier = interactions::InteractionTrackerInertiaRestingValue::Create(compositor);
            modifier.Condition(test);
            modifier.RestingValue(point);
            modifiers.Append(modifier);
        };
        append(horizontal ?
            L"this.Target.hasLeftContent && !this.Target.isFarOpen && this.Target.NaturalRestingPosition.X <= -(this.Target.isNearOpen ? contentSize : Min(contentSize, maxThreshold))" :
            L"this.Target.hasTopContent && !this.Target.isFarOpen && this.Target.NaturalRestingPosition.Y <= -(this.Target.isNearOpen ? contentSize : Min(contentSize, maxThreshold))",
            L"-contentSize");
        append(horizontal ?
            L"this.Target.hasRightContent && !this.Target.isNearOpen && this.Target.NaturalRestingPosition.X >= (this.Target.isFarOpen ? contentSize : Min(contentSize, maxThreshold))" :
            L"this.Target.hasBottomContent && !this.Target.isNearOpen && this.Target.NaturalRestingPosition.Y >= (this.Target.isFarOpen ? contentSize : Min(contentSize, maxThreshold))",
            L"contentSize");
        append(L"true", L"0");
        if (horizontal) tracker.ConfigurePositionXInertiaModifiers(modifiers);
        else tracker.ConfigurePositionYInertiaModifiers(modifiers);
    }

    void SwipeControl::update_offset(float value)
    {
        if (interacting)
        {
            auto last = lastInteracted.get();
            if (last.get() != this)
            {
                if (last) last->dismiss();
                lastInteracted = get_weak();
                Hooks::last(nullptr, nullptr);
            }
        }
        if (!tracker) return;
        auto next = value < -epsilon && !blockNear ? (horizontal ? Side::Left : Side::Top) :
            value > epsilon && !blockFar ? (horizontal ? Side::Right : Side::Bottom) : Side::None;
        if (next != Side::None && next != side && has_items(next)) update_content(next);
        auto stack = panel.get();
        if (side == Side::None || !stack) return;

        // sync_visual owns the composition clip. Use its geometry so subsequent
        // layout passes preserve both the inset and the matching input region.
        auto width = float(ActualWidth()), height = float(ActualHeight());
        float extent = horizontal ? width : height;
        float exposed = std::clamp(near_side() ? -value : value, 0.f, extent);
        float start = near_side() ? 0.f : extent - exposed;
        revealClip.get().Rect(horizontal ? Rect{ start, 0, exposed, height } : Rect{ 0, start, width, exposed });
        if (auto actions = background.get()) node(actions).sync_visual();
        auto size = float(horizontal ? stack.ActualWidth() : stack.ActualHeight()) - 1.f;
        bool now = !open || opening ? std::abs(value) > std::min(size, threshold) : std::abs(value) < size;
        if (now != reached)
        {
            reached = now;
            if (auto items = current.get(); items && items.Mode() == SwipeMode::Execute) update_colors();
        }
    }

    void SwipeControl::update_open(bool value)
    {
        mux::runtime::trace_control(*this, L"SwipeControl", L"UpdateIsOpen");
        if (open == value) return;
        open = value;
        if (auto eater = inputEater.get())
            node(eater).update(IsHitTestVisibleDescriptor, Source::Template, box_value(open));
        if (tracker)
        {
            tracker.Properties().InsertBoolean(L"isFarOpen", open && !near_side());
            tracker.Properties().InsertBoolean(L"isNearOpen", open && near_side());
        }
        if (open)
        {
            opening = true;
            if (auto items = current.get(); items && items.Mode() != SwipeMode::Execute) attach_dismissal();
        }
        else
        {
            closing = true;
            detach_dismissal();
        }
        Hooks::opened(self().as<Controls::SwipeControl>(), nullptr);
    }

    void SwipeControl::update_idle(bool value)
    {
        mux::runtime::trace_control(*this, L"SwipeControl", L"UpdateIsIdle", true);
        if (idle == value) return;
        idle = value;
        Hooks::idle(self().as<Controls::SwipeControl>(), nullptr);
    }

    void SwipeControl::settle()
    {
        interacting = false;
        auto position = tracker.Position();
        float value = horizontal ? position.x : position.y;
        update_offset(value);
        if (!tracker) return;
        if (side == Side::None) value = 0;
        auto offset = horizontal ? Position{ -value, 0, 0 } : Position{ 0, -value, 0 };
        tracker.Properties().InsertVector3(L"settled", offset);
        if (auto content = foreground.get()) content.Translation(offset);
        update_open(value != 0);
        if (open)
        {
            if (auto items = current.get(); items && items.Mode() == SwipeMode::Execute && items.Size())
            {
                auto item = items.GetAt(0);
                get_self<SwipeItem>(item)->InvokeSwipe(self().as<Controls::SwipeControl>());
            }
        }
        else clear_content();
        update_idle(true);
    }

    bool SwipeControl::remain_open()
    {
        auto items = current.get();
        return open && items && items.Mode() == SwipeMode::Execute && items.Size() &&
            items.GetAt(0).BehaviorOnInvoked() == SwipeBehaviorOnInvoked::RemainOpen;
    }

    void SwipeControl::pressed(Input::PointerRoutedEventArgs const& args)
    {
        if (!input || args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch || remain_open()) return;
        try
        {
            if (auto point = args.GetCurrentPoint(self())) input.TryRedirectForManipulation(point);
        }
        catch (hresult_access_denied const&) { /* Another interaction source owns this pointer. */ }
    }

    void SwipeControl::Close()
    {
        mux::runtime::trace_control(*this, L"SwipeControl", L"Close");
        tracking.check_thread();
        if (!open || closing || interacting || !tracker) return;
        closing = true;
        if (auto stack = panel.get(); !idle && stack)
        {
            auto start = float(horizontal ? stack.ActualWidth() : stack.ActualHeight()) * (near_side() ? -1.f : 1.f);
            tracker.TryUpdatePosition(horizontal ? Position{ start, 0, 0 } : Position{ 0, start, 0 });
        }
        auto speed = near_side() ? closeVelocity : -closeVelocity;
        tracker.TryUpdatePositionWithAdditionalVelocity(horizontal ? Position{ speed, 0, 0 } : Position{ 0, speed, 0 });
    }

    void SwipeControl::dismiss()
    {
        if (!remain_open()) Close();
    }

    void SwipeControl::attach_dismissal()
    {
        detach_dismissal();
        auto weak = get_weak();
        auto dismissOnChange = [weak](auto const&, auto const&)
        {
            if (auto control = weak.get()) control->dismiss();
        };
        if (auto site = XamlRoot())
        {
            if (auto element = site.Content())
            {
                dismissalRoot = element;
                outsidePress = node(element).AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed",
                    Input::PointerEventHandler([weak](Object const&, Input::PointerRoutedEventArgs const& args)
                    {
                        if (auto control = weak.get())
                        {
                            auto p = args.GetCurrentPoint(control->self()).Position();
                            if (p.X < 0 || p.Y < 0 || p.X > control->ActualWidth() || p.Y > control->ActualHeight()) control->dismiss();
                        }
                    }), true);
                keyDown = node(element).AddEvent(L"Microsoft.UI.Xaml.UIElement.KeyDown", Input::KeyEventHandler(dismissOnChange), true);
            }
            rootChanged = site.Changed(auto_revoke, dismissOnChange);
        }
        if (auto window = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread())
            if (auto dispatcher = window.Dispatcher())
                accelerator = dispatcher.AcceleratorKeyActivated(auto_revoke, dismissOnChange);
    }

    void SwipeControl::detach_dismissal() noexcept
    {
        if (auto element = dismissalRoot.get())
        {
            node(element).RemoveEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed", outsidePress);
            node(element).RemoveEvent(L"Microsoft.UI.Xaml.UIElement.KeyDown", keyDown);
        }
        dismissalRoot = {};
        rootChanged.revoke();
        accelerator.revoke();
    }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    using Swipe = Xaml::Controls::implementation::SwipeControl;

    SwipeTestHooks::Control SwipeTestHooks::GetLastInteractedWithSwipeControl()
    {
        return Swipe::GetLastInteractedWithSwipeControl();
    }

    bool SwipeTestHooks::GetIsOpen(Control const& value)
    {
        auto control = value ? value : GetLastInteractedWithSwipeControl();
        return control && get_self<Swipe>(control)->GetIsOpen();
    }

    bool SwipeTestHooks::GetIsIdle(Control const& value)
    {
        auto control = value ? value : GetLastInteractedWithSwipeControl();
        return control && get_self<Swipe>(control)->GetIsIdle();
    }
}

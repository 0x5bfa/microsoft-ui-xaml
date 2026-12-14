// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollViewerIRefreshInfoProviderAdapter/ScrollViewerIRefreshInfoProviderAdapter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RefreshVisualizer/RefreshInteractionRatioChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    namespace interactions = UI::Composition::Interactions;
    using Adapter = ScrollViewerIRefreshInfoProviderAdapter;
    using Preview = Xaml::Hosting::ElementCompositionPreview;
    using Node = Xaml::implementation::UIElement;
    using Direction = Adapter::Direction;
    using RatioArgs = Xaml::Controls::RefreshInteractionRatioChangedEventArgs;

    struct RefreshInfoProvider : mux::runtime::Tracked<RefreshInfoProvider,
        implements<RefreshInfoProvider, IRefreshInfoProvider, interactions::IInteractionTrackerOwner,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Tracker = Adapter::Tracker;
        using Notify = winrt::Windows::Foundation::TypedEventHandler<IRefreshInfoProvider, mux::runtime::Object>;
        using Changed = winrt::Windows::Foundation::TypedEventHandler<IRefreshInfoProvider, RatioArgs>;

        RefreshInfoProvider(Direction pull, Adapter::Size const& dimensions, UI::Composition::Compositor const& compositor) :
            direction(pull), size(dimensions), properties(compositor.CreatePropertySet())
        {
            properties.InsertScalar(InteractionRatioCompositionProperty(), 0);
        }

        double ExecutionRatio() const { return 0.8; }
        hstring InteractionRatioCompositionProperty() const { return L"InteractionRatio"; }
        UI::Composition::CompositionPropertySet CompositionProperties() const { return properties; }
        bool IsInteractingForRefresh() const { return interacting; }
        void OnRefreshStarted() { started.notify(get_strong().as<IRefreshInfoProvider>(), nullptr); }
        void OnRefreshCompleted() { completed.notify(get_strong().as<IRefreshInfoProvider>(), nullptr); }
        event_token InteractionRatioChanged(Changed const& value) { return ratios.add(value); }
        void InteractionRatioChanged(event_token const& token) noexcept { ratios.remove(token); }
        event_token IsInteractingForRefreshChanged(Notify const& value) { return interactionsChanged.add(value); }
        void IsInteractingForRefreshChanged(event_token const& token) noexcept { interactionsChanged.remove(token); }
        event_token RefreshStarted(Notify const& value) { return started.add(value); }
        void RefreshStarted(event_token const& token) noexcept { started.remove(token); }
        event_token RefreshCompleted(Notify const& value) { return completed.add(value); }
        void RefreshCompleted(event_token const& token) noexcept { completed.remove(token); }

        void set_interacting(bool value)
        {
            value = value && !peeking;
            if (interacting == value) return;
            interacting = value;
            interactionsChanged.notify(get_strong().as<IRefreshInfoProvider>(), nullptr);
        }

        void ValuesChanged(Tracker const&, interactions::InteractionTrackerValuesChangedArgs const& args)
        {
            bool vertical = direction == Direction::TopToBottom || direction == Direction::BottomToTop;
            double dimension = vertical ? size.Height : size.Width;
            double distance = vertical ? args.Position().y : args.Position().x;
            if (direction == Direction::TopToBottom || direction == Direction::LeftToRight) distance = -distance;
            auto ratio = dimension == 0 ? 1.0 : std::min(1.0, distance / dimension);
            properties.InsertScalar(InteractionRatioCompositionProperty(), float(ratio));

            // Expressions consume every change. Managed listeners get the first
            // and every sixth change, plus all samples close to a state boundary.
            if (count == 0 || std::abs(ratio) < 0.05 || std::abs(ratio - ExecutionRatio()) < 0.05)
            {
                ratios.notify(get_strong().as<IRefreshInfoProvider>(),
                    make<Xaml::Controls::implementation::RefreshInteractionRatioChangedEventArgs>(ratio));
                count = 1;
            }
            else count = count >= 5 ? 0 : count + 1;
        }

        void InteractingStateEntered(Tracker const&, interactions::InteractionTrackerInteractingStateEnteredArgs const&)
        {
            set_interacting(true);
        }
        void InertiaStateEntered(Tracker const&, interactions::InteractionTrackerInertiaStateEnteredArgs const&)
        {
            set_interacting(false);
        }

        // Only direct input starts or ends an interaction for refresh.
        void IdleStateEntered(Tracker const&, interactions::InteractionTrackerIdleStateEnteredArgs const&) {}
        void CustomAnimationStateEntered(Tracker const&, interactions::InteractionTrackerCustomAnimationStateEnteredArgs const&) {}
        void RequestIgnored(Tracker const&, interactions::InteractionTrackerRequestIgnoredArgs const&) {}
        bool peeking{};

    private:
        Direction direction;
        Adapter::Size size;
        UI::Composition::CompositionPropertySet properties;
        bool interacting{};
        int count{};
        mux::runtime::CollectionEvent<Notify> started{ tracking }, completed{ tracking }, interactionsChanged{ tracking };
        mux::runtime::CollectionEvent<Changed> ratios{ tracking };
    };

    Adapter::ScrollViewerIRefreshInfoProviderAdapter(Direction const& pull, IAdapterAnimationHandler const& animations) :
        direction(pull)
    {
        handler.set(animations);
    }

    Adapter::~ScrollViewerIRefreshInfoProviderAdapter()
    {
        detach();
    }

    bool Adapter::vertical() const
    {
        return direction == Direction::TopToBottom || direction == Direction::BottomToTop;
    }

    bool Adapter::far_edge() const
    {
        return direction == Direction::BottomToTop || direction == Direction::RightToLeft;
    }

    Adapter::Element Adapter::content()
    {
        if (auto scroll = viewer.get()) return scroll.Content().try_as<Element>();
        return nullptr;
    }

    void Adapter::detach() noexcept
    {
        loaded.revoke();
        manipulationCompleted.revoke();
        changing.revoke();
        started.revoke();
        completed.revoke();
        batchDone.revoke();
        batch = nullptr;
        if (auto scroll = eventSource.get(); scroll && pointer.value)
            Node::node(scroll).RemoveEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed", pointer);
        eventSource = {};
        pointer = {};
        try
        {
            if (tracker) tracker.InteractionSources().RemoveAll();
            for (auto const& element : { visualizer.get(), animatedContent.get() })
            {
                if (!element) continue;
                auto target = Preview::GetElementVisual(element);
                target.StopAnimation(vertical() ? L"Translation.Y" : L"Translation.X");
                target.Properties().InsertVector3(L"Translation", {});
            }
        }
        catch (hresult_error const&) { /* The composition island may already have shut down. */ }
        visualizer = {};
        animatedContent = {};
        source = nullptr;
        tracker = nullptr;
    }

    IRefreshInfoProvider Adapter::AdaptFromTree(Element const& root, Size const& size)
    {
        if (auto scroll = find_refresh_source<Viewer>(root)) return Adapt(scroll, size);
        return nullptr;
    }

    IRefreshInfoProvider Adapter::Adapt(Viewer const& scroll, Size const& size)
    {
        tracking.check_thread();
        if (!scroll) throw hresult_invalid_argument(L"Adaptee cannot be null.");
        detach();
        provider.set(nullptr);
        viewer.set(scroll);
        if (!scroll.Content()) throw hresult_invalid_argument(L"Adaptee's content property cannot be null.");
        auto child = content();
        if (!child) throw hresult_invalid_argument(L"Adaptee's content property must be a UIElement.");

        auto compositor = Preview::GetElementVisual(child).Compositor();
        auto info = make<RefreshInfoProvider>(direction, size, compositor);
        provider.set(info);
        auto weak = get_weak();
        started = info.RefreshStarted(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto adapter = weak.get()) adapter->refresh_started();
        });
        completed = info.RefreshCompleted(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto adapter = weak.get()) adapter->refresh_completed();
        });
        tracker = Tracker::CreateWithOwner(compositor, info.as<interactions::IInteractionTrackerOwner>());
        tracker.MinPosition({});
        tracker.MaxPosition({});
        tracker.MinScale(1);
        tracker.MaxScale(1);
        if (Xaml::Media::VisualTreeHelper::GetParent(child)) attach_input();
        else loaded = scroll.Loaded(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto adapter = weak.get()) adapter->attach_input();
        });

        eventSource = scroll;
        pointer = Node::node(scroll).AddEvent(L"Microsoft.UI.Xaml.UIElement.PointerPressed",
            Xaml::Input::PointerEventHandler([weak](auto const&, auto const& args)
            {
                if (auto adapter = weak.get()) adapter->pressed(args);
            }), true);
        manipulationCompleted = scroll.DirectManipulationCompleted(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto adapter = weak.get())
                if (auto current = adapter->provider.get()) get_self<RefreshInfoProvider>(current)->set_interacting(false);
        });
        changing = scroll.ViewChanging(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto adapter = weak.get(); adapter && !adapter->at_edge())
                if (auto current = adapter->provider.get()) get_self<RefreshInfoProvider>(current)->set_interacting(false);
        });
        return info;
    }

    void Adapter::attach_input()
    {
        auto child = content();
        if (!child) throw hresult_invalid_argument(L"Adaptee's content property must be a UIElement.");
        auto parent = Xaml::Media::VisualTreeHelper::GetParent(child).try_as<Element>();
        if (!parent) throw hresult_invalid_argument(L"Adaptee's content's parent must be a UIElement.");
        // Without a separate ScrollContentPresenter the viewer owns its visual's
        // interaction source. Use its child to keep pull and scroll independent.
        if (parent == viewer.get()) parent = child;
        source = interactions::VisualInteractionSource::Create(Preview::GetElementVisual(parent));
        using Mode = interactions::InteractionSourceMode;
        using Chain = interactions::InteractionChainingMode;
        source.ManipulationRedirectionMode(interactions::VisualInteractionSourceRedirectionMode::CapableTouchpadOnly);
        source.ScaleSourceMode(Mode::Disabled);
        source.PositionXSourceMode(vertical() ? Mode::Disabled : Mode::EnabledWithInertia);
        source.PositionYSourceMode(vertical() ? Mode::EnabledWithInertia : Mode::Disabled);
        source.PositionXChainingMode(vertical() ? Chain::Auto : Chain::Never);
        source.PositionYChainingMode(vertical() ? Chain::Never : Chain::Auto);
        tracker.InteractionSources().Add(source);
        loaded.revoke();
    }

    bool Adapter::at_edge()
    {
        auto scroll = viewer.get();
        if (!scroll) return false;
        auto offset = vertical() ? scroll.VerticalOffset() : scroll.HorizontalOffset();
        auto range = vertical() ? scroll.ScrollableHeight() : scroll.ScrollableWidth();
        return far_edge() ? offset > range - 1 : offset < 1;
    }

    void Adapter::pressed(Xaml::Input::PointerRoutedEventArgs const& args)
    {
        if (!source || args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch) return;
        if (auto point = args.GetCurrentPoint(nullptr))
        {
            try { source.TryRedirectForManipulation(point); }
            catch (hresult_access_denied const&) { return; }
            if (auto info = provider.get()) get_self<RefreshInfoProvider>(info)->peeking = !at_edge();
        }
    }

    void Adapter::SetAnimations(Element const& element)
    {
        if (!element) throw hresult_invalid_argument(L"The refreshVisualizerContainer cannot be null.");
        auto child = content();
        if (auto custom = handler.get())
        {
            custom.InteractionTrackerAnimation(element, child, tracker);
            return;
        }
        visualizer = element;
        animatedContent = child;
        Preview::SetIsTranslationEnabled(element, true);
        if (child) Preview::SetIsTranslationEnabled(child, true);
        follow_tracker();
    }

    void Adapter::follow_tracker()
    {
        auto element = visualizer.get();
        auto child = animatedContent.get();
        if (!element || !child || !tracker) return;
        auto indicator = Preview::GetElementVisual(element);
        auto body = Preview::GetElementVisual(child);
        auto compositor = indicator.Compositor();
        auto property = vertical() ? L"Translation.Y" : L"Translation.X";
        auto start = [&](UI::Composition::Visual const& target, hstring const& expression)
        {
            auto animation = compositor.CreateExpressionAnimation(expression);
            animation.SetReferenceParameter(L"indicator", indicator);
            animation.SetReferenceParameter(L"tracker", tracker);
            animation.SetScalarParameter(L"sign", far_edge() ? -1.f : 1.f);
            target.StartAnimation(property, animation);
        };
        start(indicator, vertical() ?
            L"sign * (-indicator.Size.Y + Min(indicator.Size.Y, -sign * tracker.Position.Y))" :
            L"sign * (-indicator.Size.X + Min(indicator.Size.X, -sign * tracker.Position.X))");
        start(body, vertical() ?
            L"sign * Clamp(-sign * tracker.Position.Y, -indicator.Size.Y * 0.4, indicator.Size.Y)" :
            L"sign * Clamp(-sign * tracker.Position.X, -indicator.Size.X * 0.4, indicator.Size.X)");
    }

    void Adapter::animate_to(float ratio)
    {
        auto element = visualizer.get();
        auto child = animatedContent.get();
        if (!element || !child) return;
        auto indicator = Preview::GetElementVisual(element);
        auto body = Preview::GetElementVisual(child);
        auto compositor = indicator.Compositor();
        auto dimension = (vertical() ? indicator.Size().y : indicator.Size().x) * (far_edge() ? -1.f : 1.f);
        auto animate = [&](UI::Composition::Visual const& target, float to)
        {
            auto animation = compositor.CreateScalarKeyFrameAnimation();
            animation.InsertKeyFrame(1.f, to);
            animation.Duration(std::chrono::milliseconds(100));
            target.StartAnimation(vertical() ? L"Translation.Y" : L"Translation.X", animation);
        };
        batchDone.revoke();
        batch = nullptr;
        if (ratio == 0)
        {
            batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
            batchDone = batch.Completed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto adapter = weak.get())
                {
                    adapter->batchDone.revoke();
                    adapter->batch = nullptr;
                    adapter->follow_tracker();
                }
            });
        }
        animate(indicator, dimension * (ratio - 1));
        animate(body, dimension * ratio);
        if (batch) batch.End();
    }

    void Adapter::refresh_started()
    {
        auto child = content();
        if (child) child.CancelDirectManipulations();
        auto info = provider.get();
        auto ratio = info ? info.ExecutionRatio() : 0.8;
        if (auto custom = handler.get()) custom.RefreshRequestedAnimation(nullptr, child, ratio);
        else animate_to(float(ratio));
    }

    void Adapter::refresh_completed()
    {
        if (auto custom = handler.get()) custom.RefreshCompletedAnimation(nullptr, content());
        else animate_to(0);
    }
}

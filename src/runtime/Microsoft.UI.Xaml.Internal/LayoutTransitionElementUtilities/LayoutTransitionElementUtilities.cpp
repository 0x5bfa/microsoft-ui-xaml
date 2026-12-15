// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "LayoutTransitionElementUtilities.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.mux.h"
#include "runtime/Microsoft.UI.Xaml.Internal/LayoutTransitionElementUtilities/Transitions.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace mux::runtime
{
    using Node = xaml::implementation::UIElement;
    using Board = xaml::Media::Animation::Storyboard;
    using Preview = xaml::Hosting::ElementCompositionPreview;

    // Keep overlays out of the panel's child collection and normal layout.
    // The parent owns the proxy. The sampled element may outlive the layer.
    struct LayoutTransition
    {
        winrt::weak_ref<Visual> source;
        tracker_ref<Visual> proxy, held;
        tracker_ref<Board> animation;
        winrt::event_token completion{};
        Point origin{};
        bool playing{}, unloading{}, attached{ true };
        winrt::Microsoft::UI::Composition::CompositionVisualSurface sample{ nullptr };
        winrt::Microsoft::UI::Composition::SpriteVisual sprite{ nullptr };

        LayoutTransition(Node& owner, Visual const& from, Visual const& element)
            : source(from), proxy(owner.tracking), held(owner.tracking), animation(owner.tracking)
        {
            proxy.set(element);
        }

        void draw(Surface& surface, double alpha)
        {
            if (!attached) return;
            auto from = source.get();
            auto element = proxy.get();
            if (!from || !element || !element.XamlRoot() || from.XamlRoot() != element.XamlRoot() ||
                from.Visibility() != xaml::Visibility::Visible) return;
            auto size = from.RenderSize();
            if (size.Width <= 0 || size.Height <= 0) return;
            if (!sample)
            {
                auto compositor = surface.container.Compositor();
                auto visual = compositor.CreateVisualSurface();
                visual.SourceVisual(Preview::GetElementVisual(from));
                auto copy = compositor.CreateSpriteVisual();
                copy.Brush(compositor.CreateSurfaceBrush(visual));
                Preview::SetElementChildVisual(element, copy);
                sample = visual;
                sprite = copy;
            }
            sample.SourceSize({ size.Width, size.Height });
            sprite.Size({ size.Width, size.Height });
            element.Measure(size);
            element.Arrange({ origin.X, origin.Y, size.Width, size.Height });
            if (Node::node(element).visual_parent()) Node::node(element).draw(surface, alpha);
        }
    };

    namespace transitions
    {
        using Trigger = xaml::TransitionTrigger;
        using Parent = xaml::TransitionParent;
        using Effect = xaml::Media::Animation::implementation::Transition;
        using Layer = xaml::Internal::implementation::LayoutTransitionElementUtilities;

        static bool is_proxy(Visual const& parent, Visual const& element)
        {
            auto& state = Node::node(parent).compositionState;
            return state && std::any_of(state->overlays.begin(), state->overlays.end(),
                [&](auto const& layer) { return layer->proxy.get() == element; });
        }

        static auto collection(Node& item, Visual const& parent)
        {
            auto list = item.Transitions();
            if (!list && parent)
            {
                if (auto panel = parent.try_as<xaml::Controls::Panel>()) list = panel.ChildrenTransitions();
                else if (auto presenter = parent.try_as<xaml::Controls::ContentPresenter>()) list = presenter.ContentTransitions();
                else if (auto content = parent.try_as<xaml::Controls::ContentControl>()) list = content.ContentTransitions();
            }
            return list;
        }

        static void finish(std::shared_ptr<LayoutTransition> const& layer)
        {
            if (!layer->playing) return;
            auto proxy = layer->proxy.get();
            auto element = layer->source.get();
            auto parent = Node::node(proxy).visual_parent();
            auto animation = layer->animation.get();
            auto unloading = layer->unloading;
            layer->playing = false;
            animation.Completed(layer->completion);
            animation.Stop();
            if (!parent || !element) return;
            Layer::DestroyLayoutTransitionElement(element, parent, proxy);
            if (!unloading) return;
            auto& item = Node::node(layer->held.get());
            if (item.visual_parent()) return;
            for (auto const& weak : item.compositionState->removals)
                if (auto other = weak.lock(); other && other->playing) return;
            item.compositionState->removals.clear();
            item.connect(nullptr);
        }

        void cancel(Node& item)
        {
            if (!item.compositionState) return;
            auto copies = item.compositionState->copies;
            auto& removals = item.compositionState->removals;
            copies.insert(copies.end(), removals.begin(), removals.end());
            for (auto& weak : copies)
                if (auto layer = weak.lock()) finish(layer);
        }

        static bool run(Node& item, Rect const& previous, Trigger trigger)
        {
            auto parent = item.visual_parent();
            auto root = item.XamlRoot();
            if (!root || !parent || is_proxy(parent, item.self())) return false;
            auto list = collection(item, parent);
            if (!list || !list.Size()) return false;
            BOOL enabled = TRUE;
            SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
            if (!enabled) return false;

            auto source = item.self();
            auto siblings = Node::node(parent).children();
            auto index = uint32_t(std::find(siblings.begin(), siblings.end(), source) - siblings.begin());
            bool started{};
            try
            {
                for (auto const& effect : list)
                {
                    auto transition = effect.try_as<xaml::Media::Animation::ITransitionPrivate>();
                    if (!transition || !transition.ParticipatesInTransition(source, trigger)) continue;
                    auto boards = winrt::single_threaded_vector<Board>();
                    auto placement = Parent::ParentToCommonParent;
                    transition.CreateStoryboard(source, previous, item.bounds, trigger, boards, placement);
                    if (!boards.Size()) continue;

                    auto target = parent;
                    if (placement == Parent::ParentToRoot) target = root.Content();
                    else if (placement == Parent::ParentToGrandParent)
                        if (auto grand = Node::node(parent).visual_parent()) target = grand;
                    auto origin = parent.TransformToVisual(target).TransformPoint({ item.bounds.X, item.bounds.Y });
                    auto delay = Effect::stagger(effect, index);
                    for (auto const& board : boards)
                    {
                        auto subject = Effect::source(board, source);
                        auto proxy = Layer::CreateLayoutTransitionElement(subject, target);
                        auto layer = Node::node(target).compositionState->overlays.back();
                        layer->origin = subject == source ? origin : subject.TransformToVisual(target).TransformPoint({ 0, 0 });
                        layer->animation.set(board);
                        layer->unloading = trigger == Trigger::Unload;
                        if (layer->unloading)
                        {
                            layer->held.set(source);
                            if (!item.compositionState) item.compositionState = std::make_shared<CompositionState>();
                            item.compositionState->removals.emplace_back(layer);
                        }
                        layer->playing = true;
                        Effect::prepare(board, proxy);
                        if (delay.count())
                        {
                            auto start = delay;
                            if (auto offset = board.BeginTime()) start += offset.Value();
                            board.BeginTime(start);
                        }
                        layer->completion = board.Completed([weak = std::weak_ptr<LayoutTransition>(layer)](auto&&, auto&&)
                        {
                            if (auto current = weak.lock()) finish(current);
                        });
                        board.Begin();
                        started |= layer->playing;
                    }
                }
            }
            catch (...)
            {
                cancel(item);
                throw;
            }
            return started;
        }

        void interrupt_unload(Node& item)
        {
            auto state = item.compositionState;
            if (!state || !item.presented) return;
            for (auto const& weak : state->removals)
                if (auto layer = weak.lock(); layer && layer->playing && layer->unloading)
                {
                    auto previous = *item.presented;
                    cancel(item);
                    state->reparent = previous;
                    return;
                }
        }

        bool unload(Node& item)
        {
            cancel(item);
            auto host = item.host();
            return item.presented && host && host->composition && !host->closing &&
                run(item, *item.presented, Trigger::Unload);
        }

        void present(Node& item)
        {
            if (item.presented) cancel(item);
            if (auto state = item.compositionState; state && state->reparent)
            {
                auto previous = *state->reparent;
                state->reparent.reset();
                run(item, previous, Trigger::Reparent);
            }
            else run(item, item.presented.value_or(item.bounds), item.presented ? Trigger::Layout : Trigger::Load);
        }
    }

    void CompositionState::draw_transitions(Surface& surface, double alpha)
    {
        auto snapshot = overlays;
        for (auto const& layer : snapshot) layer->draw(surface, alpha);
    }

    void CompositionState::connect_transitions(xaml::XamlRoot const& root)
    {
        auto snapshot = overlays;
        for (auto const& layer : snapshot)
        {
            if (!root && layer->playing) transitions::finish(layer);
            else if (layer->attached)
                if (auto element = layer->proxy.get()) Node::node(element).connect(root);
        }
    }

    bool CompositionState::redirected()
    {
        std::erase_if(copies, [](auto const& weak)
        {
            auto layer = weak.lock();
            return !layer || !layer->attached;
        });
        return !copies.empty();
    }
}

namespace winrt::Microsoft::UI::Xaml::Internal::implementation
{
    using namespace mux::runtime;
    using Utilities = LayoutTransitionElementUtilities;

    static CompositionState& ensure_state(Node& element)
    {
        if (!element.compositionState)
        {
            element.compositionState = std::make_shared<CompositionState>();
            element.compositionState->visible = element.presented.has_value();
        }
        return *element.compositionState;
    }

    Xaml::UIElement Utilities::CreateLayoutTransitionElement(Xaml::UIElement const& source, Xaml::UIElement const& parent)
    {
        if (!source) throw hresult_invalid_argument();
        auto root = source.XamlRoot();
        auto target = parent;
        if (!target && root) target = root.Content();
        if (!target || (root && target.XamlRoot() && root != target.XamlRoot())) throw hresult_invalid_argument();
        for (auto item = target; item; item = Node::node(item).visual_parent())
            if (item == source) throw hresult_invalid_argument();

        Controls::Border proxy;
        proxy.IsHitTestVisible(false);
        auto& owner = Node::node(target);
        auto layer = std::make_shared<LayoutTransition>(owner, source, proxy);
        auto& overlays = ensure_state(owner).overlays;
        auto& copies = ensure_state(Node::node(source)).copies;
        copies.emplace_back(layer);
        owner.adopt(proxy);
        overlays.push_back(std::move(layer));
        return proxy;
    }

    void Utilities::DestroyLayoutTransitionElement(Xaml::UIElement const& source, Xaml::UIElement const& parent,
        Xaml::UIElement const& proxy)
    {
        if (!source || !proxy) throw hresult_invalid_argument();
        auto target = Node::node(proxy).visual_parent();
        if (!target || (parent && parent != target)) throw hresult_invalid_argument();
        auto& owner = Node::node(target);
        if (!owner.compositionState) throw hresult_invalid_argument();
        auto& overlays = owner.compositionState->overlays;
        auto removed = std::erase_if(overlays, [&](auto const& layer)
        {
            if (layer->source.get() != source || layer->proxy.get() != proxy) return false;
            layer->attached = false;
            return true;
        });
        if (!removed) throw hresult_invalid_argument();
        Preview::SetElementChildVisual(proxy, nullptr);
        Node::node(proxy).presented.reset();
        owner.orphan(proxy);
    }
}

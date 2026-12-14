// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "ThemeTimelines.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    namespace
    {
        using namespace transitions;
        using Edge = Controls::Primitives::EdgeTransitionLocation;
        using Effect = Animation::Transition;

        bool has_add_delete(Element const& element)
        {
            auto has = [](Animation::TransitionCollection const& list)
            {
                if (list)
                    for (auto const& effect : list)
                        if (effect.try_as<Animation::AddDeleteThemeTransition>()) return true;
                return false;
            };
            if (has(element.Transitions())) return true;
            auto owner = Xaml::implementation::UIElement::node(element).visual_parent();
            if (!owner) return false;
            if (auto panel = owner.try_as<Controls::Panel>()) return has(panel.ChildrenTransitions());
            if (auto content = owner.try_as<Controls::ContentControl>()) return has(content.ContentTransitions());
            if (auto presenter = owner.try_as<Controls::ContentPresenter>()) return has(presenter.ContentTransitions());
            return false;
        }

        bool participates(Effect const& effect, Element const& element, Trigger trigger)
        {
            if (element && is_recycled(element)) return false;
            bool load = trigger == Trigger::Load;
            bool unload = trigger == Trigger::Unload;
            bool layout = trigger == Trigger::Layout;
            if (effect.try_as<Animation::RepositionThemeTransition>()) return layout || trigger == Trigger::Reparent;
            if (effect.try_as<Animation::ContentThemeTransition>()) return true;
            if (effect.try_as<Animation::EntranceThemeTransition>()) return load;
            if (effect.try_as<Animation::PopupThemeTransition>() ||
                effect.try_as<Animation::NavigationThemeTransition>()) return load || unload;
            if (effect.try_as<Animation::EdgeUIThemeTransition>() ||
                effect.try_as<Animation::PaneThemeTransition>()) return load || unload || layout;
            if (effect.try_as<Animation::AddDeleteThemeTransition>()) return !context(element).fast;
            if (effect.try_as<Animation::ReorderThemeTransition>())
            {
                auto change = context(element);
                return (load || layout || trigger == Trigger::Reparent) && (!change.provider || change.reordered);
            }
            // Transition itself has no generator. Composed implementations
            // receive the private interface through the outer object.
            throw hresult_not_implemented();
        }

        Point distance(Edge edge, Rect const& destination)
        {
            switch (edge)
            {
            case Edge::Top: return { 0, -destination.Height };
            case Edge::Bottom: return { 0, destination.Height };
            case Edge::Right: return { destination.Width, 0 };
            case Edge::Left: return { -destination.Width, 0 };
            default: throw hresult_invalid_argument();
            }
        }

        void panel(Tracks& tracks, Trigger trigger, Point delta, Edge edge, bool pane)
        {
            bool leaving = trigger == Trigger::Unload;
            Point from{}, to{};
            if (trigger == Trigger::Layout) from = delta;
            else if (leaving) to = distance(edge, tracks.bounds);
            else from = distance(edge, tracks.bounds);
            int story = pane ? (leaving ? TAS_HIDEPANEL : TAS_SHOWPANEL) :
                (leaving ? TAS_HIDEEDGEUI : TAS_SHOWEDGEUI);
            int target = pane ? (leaving ? TA_HIDEPANEL_TARGET : TA_SHOWPANEL_TARGET) :
                (leaving ? TA_HIDEEDGEUI_TARGET : TA_SHOWEDGEUI_TARGET);
            tracks.theme(story, target, from, to);
            if (pane && trigger != Trigger::Layout)
            {
                // The clip moves in the opposite direction so its edge
                // remains fixed while the pane enters or leaves the slot.
                tracks.theme(story, target, { -from.X, -from.Y }, { -to.X, -to.Y }, true);
            }
        }
    }

    bool Transition::ParticipatesInTransition(Xaml::UIElement const& element, Xaml::TransitionTrigger const& trigger)
    {
        tracking.check_thread();
        return participates(get_strong().as<Animation::Transition>(), element, trigger);
    }

    void Transition::CreateStoryboard(Xaml::UIElement const& element, transitions::Rect const& start,
        transitions::Rect const& destination, Xaml::TransitionTrigger const& trigger,
        transitions::Boards const& boards, Xaml::TransitionParent& parent)
    {
        using namespace transitions;
        tracking.check_thread();
        if (!element || !boards) throw hresult_invalid_argument();
        auto effect = get_strong().as<Animation::Transition>();
        if (!participates(effect, element, trigger)) return;
        parent = trigger == Trigger::Reparent ? Parent::ParentToRoot : Parent::ParentToCommonParent;
        if (auto navigation = effect.try_as<Animation::NavigationThemeTransition>())
            return navigate(navigation, element, destination, trigger, boards);

        Point delta{ start.X - destination.X, start.Y - destination.Y };
        auto change = context(element);
        if (effect.try_as<Animation::AddDeleteThemeTransition>())
        {
            if (change.reordered || change.reset || (change.provider && !change.known())) return;
            return collection(change, element, start, destination, trigger, boards, parent);
        }
        if (effect.try_as<Animation::ReorderThemeTransition>())
        {
            if (change.known() && !change.reordered && has_add_delete(element)) return;
            return collection(change, element, start, destination, trigger, boards, parent);
        }

        Tracks tracks(element, destination);
        if (effect.try_as<Animation::RepositionThemeTransition>())
        {
            if (change.deleting && !change.fast && has_add_delete(element)) return;
            tracks.theme(TAS_REPOSITION, TA_REPOSITION_TARGET, delta);
        }
        else if (auto entrance = effect.try_as<Animation::EntranceThemeTransition>())
        {
            if (change.provider && change.known()) return;
            if (element.try_as<Controls::ListViewBaseHeaderItem>()) parent = Parent::ParentToGrandParent;
            tracks.theme(TAS_ENTERPAGE, TA_ENTERPAGE_TARGET,
                { float(entrance.FromHorizontalOffset()), float(entrance.FromVerticalOffset()) });
        }
        else if (auto content = effect.try_as<Animation::ContentThemeTransition>())
        {
            if (change.provider && !change.reset) return;
            parent = element.try_as<Controls::ListViewBaseHeaderItem>() ?
                Parent::ParentToGrandParent : Parent::ParentToCommonParent;
            // A layout change has both an old and a new copy. Each needs
            // its own transition element and independent opacity channel.
            if (trigger != Trigger::Load)
            {
                Tracks leaving(element, destination);
                leaving.theme(TAS_TRANSITIONCONTENT, TA_TRANSITIONCONTENT_OUTGOING, delta, delta);
                leaving.append(boards);
            }
            if (trigger != Trigger::Unload)
                tracks.theme(TAS_TRANSITIONCONTENT, TA_TRANSITIONCONTENT_INCOMING,
                    { float(content.HorizontalOffset()), float(content.VerticalOffset()) });
        }
        else if (auto popup = effect.try_as<Animation::PopupThemeTransition>())
        {
            if (trigger == Trigger::Load)
                tracks.theme(TAS_SHOWPOPUP, TA_SHOWPOPUP_TARGET,
                    { float(popup.FromHorizontalOffset()), float(popup.FromVerticalOffset()) });
            else tracks.theme(TAS_HIDEPOPUP, TA_HIDEPOPUP_TARGET);
        }
        else if (auto edge = effect.try_as<Animation::EdgeUIThemeTransition>())
            panel(tracks, trigger, delta, edge.Edge(), false);
        else if (auto pane = effect.try_as<Animation::PaneThemeTransition>())
            panel(tracks, trigger, delta, pane.Edge(), true);
        tracks.append(boards);
    }
}

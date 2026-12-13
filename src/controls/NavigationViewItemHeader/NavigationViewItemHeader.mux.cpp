// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/NavigationViewItemHeader/NavigationViewItemHeader.mux.h"
#include "controls/NavigationView/NavigationView.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NavigationViewItemHeader::NavigationViewItemHeader()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::NavigationViewItemHeader>())));
        initialize(IsEnabledDescriptor, box_value(false));
        initialize(IsTabStopDescriptor, box_value(false));
    }

    NavigationViewItemHeader::~NavigationViewItemHeader()
    {
        try { unwatch(); } catch (...) {}
    }

    void NavigationViewItemHeader::unwatch()
    {
        if (auto view = navigation.get())
        {
            view.UnregisterPropertyChangedCallback(Controls::NavigationView::IsPaneOpenProperty(), navOpen);
            view.UnregisterPropertyChangedCallback(Controls::NavigationView::DisplayModeProperty(), navMode);
            view.UnregisterPropertyChangedCallback(Controls::NavigationView::PaneDisplayModeProperty(), navPane);
        }
        if (auto pane = split.get())
        {
            pane.UnregisterPropertyChangedCallback(Controls::SplitView::IsPaneOpenProperty(), splitOpen);
            pane.UnregisterPropertyChangedCallback(Controls::SplitView::DisplayModeProperty(), splitMode);
        }
        navigation = {};
        split = {};
    }

    void NavigationViewItemHeader::changing_root(bool live)
    {
        if (!live) unwatch();
        NavigationViewItemBase::changing_root(live);
    }

    void NavigationViewItemHeader::observe()
    {
        Controls::NavigationView view{ nullptr };
        Controls::SplitView pane{ nullptr };
        int level{};
        for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
        {
            if (parent.try_as<Controls::NavigationViewItem>()) ++level;
            if (!pane) pane = parent.try_as<Controls::SplitView>();
            view = parent.try_as<Controls::NavigationView>();
            if (view) break;
        }
        if (view && !pane)
            pane = get_self<NavigationView>(view)->GetTemplateChild(L"RootSplitView").try_as<Controls::SplitView>();
        if (navigation.get() == view && split.get() == pane && level == depth) return;
        unwatch();
        depth = level;
        navigation = view;
        split = pane;
        auto changed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->update_state(true);
        };
        if (view)
        {
            navOpen = view.RegisterPropertyChangedCallback(Controls::NavigationView::IsPaneOpenProperty(), changed);
            navMode = view.RegisterPropertyChangedCallback(Controls::NavigationView::DisplayModeProperty(), changed);
            navPane = view.RegisterPropertyChangedCallback(Controls::NavigationView::PaneDisplayModeProperty(), changed);
        }
        if (pane)
        {
            splitOpen = pane.RegisterPropertyChangedCallback(Controls::SplitView::IsPaneOpenProperty(), changed);
            splitMode = pane.RegisterPropertyChangedCallback(Controls::SplitView::DisplayModeProperty(), changed);
        }
        update_state(false);
    }

    void NavigationViewItemHeader::prepare()
    {
        NavigationViewItemBase::prepare();
        if (!applied) return;
        observe();
        auto surface = host();
        if (!animated && surface && surface->composition)
        {
            auto visual = GetVisualInternal();
            auto compositor = visual.Compositor();
            auto easing = compositor.CreateCubicBezierEasingFunction({ 0, .35f }, { .15f, 1 });
            auto move = compositor.CreateVector3KeyFrameAnimation();
            move.Target(L"Offset");
            move.InsertExpressionKeyFrame(1, L"this.FinalValue", easing);
            move.Duration(std::chrono::milliseconds(200));
            auto animations = compositor.CreateImplicitAnimationCollection();
            animations.Insert(L"Offset", move);
            visual.ImplicitAnimations(animations);
            animated = true;
        }
    }

    void NavigationViewItemHeader::OnApplyTemplate()
    {
        header = GetTemplateChild(L"NavigationViewItemHeaderRootGrid").try_as<Controls::Grid>();
        observe();
    }

    void NavigationViewItemHeader::update_state(bool transitions)
    {
        if (!applied) return;
        auto view = navigation.get();
        auto pane = split.get();
        bool compact{};
        if (pane)
        {
            auto mode = pane.DisplayMode();
            compact = !pane.IsPaneOpen() && (mode == SplitViewDisplayMode::CompactInline || mode == SplitViewDisplayMode::CompactOverlay);
        }
        else if (view)
            compact = !view.IsPaneOpen() && view.DisplayMode() != NavigationViewDisplayMode::Minimal;
        bool collapsed = compact && !depth;
        if (!go_to_state(collapsed ? L"HeaderTextCollapsed" : L"HeaderTextVisible", transitions) && !Template())
        {
            if (auto child = visual.get())
                node(child).update(VisibilityDescriptor, Source::Template,
                    collapsed ? std::optional<Object>{ box_value(Xaml::Visibility::Collapsed) } : std::nullopt);
        }
        if (view) go_to_state(view.PaneDisplayMode() == NavigationViewPaneDisplayMode::Top ? L"TopMode" : L"LeftMode", transitions);
        if (auto grid = header.get())
        {
            auto margin = grid.Margin();
            if (margin.Left != 31. * depth)
            {
                margin.Left = 31. * depth;
                grid.Margin(margin);
            }
        }
    }
}

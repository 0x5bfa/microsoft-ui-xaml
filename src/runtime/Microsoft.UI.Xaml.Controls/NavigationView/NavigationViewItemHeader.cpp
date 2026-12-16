// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItemHeader.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NavigationViewItemHeader::NavigationViewItemHeader()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::NavigationViewItemHeader>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsEnabledDescriptor, box_value(false));
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(HorizontalContentAlignmentDescriptor, box_value(Xaml::HorizontalAlignment::Stretch));
        initialize(mux::runtime::descriptor(Automation::AutomationProperties::AccessibilityViewProperty()),
            box_value(Automation::Peers::AccessibilityView::Raw));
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

    NavigationViewItemHeader::Visual NavigationViewItemHeader::default_content()
    {
        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        grid.Name(L"NavigationViewItemHeaderRootGrid");
        auto group = [&](hstring const& name, hstring const& first, hstring const& second)
        {
            Xaml::VisualStateGroup states;
            get_self<Xaml::implementation::VisualStateGroup>(states)->name = name;
            for (auto const& entry : { first, second })
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = entry;
                states.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(grid).Append(states);
        };
        group(L"PaneStates", L"HeaderTextVisible", L"HeaderTextCollapsed");
        group(L"DisplayModeStates", L"LeftMode", L"TopMode");
        Controls::Grid inner;
        inner.Name(L"InnerHeaderGrid");
        inner.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
        Controls::TextBlock label;
        label.Name(L"HeaderText");
        label.VerticalAlignment(Xaml::VerticalAlignment::Center);
        label.Margin({ 0, -1, 0, -1 });
        label.FontSize(14);
        label.FontWeight({ 600 });
        label.OpticalMarginAlignment(Xaml::OpticalMarginAlignment::TrimSideBearings);
        label.Text(mux::runtime::item_text(Content()));
        inner.Children().Append(label);
        grid.Children().Append(inner);
        header = grid;
        return grid;
    }

    void NavigationViewItemHeader::replaced(Property const& key, Object const& old, Object const& value)
    {
        NavigationViewItemBase::replaced(key, old, value);
        if (applied && !Template() && (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor ||
            &key == &ContentTemplateSelectorDescriptor)) update_state(false);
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
        bool top = view && view.PaneDisplayMode() == NavigationViewPaneDisplayMode::Top;
        go_to_state(collapsed ? L"HeaderTextCollapsed" : L"HeaderTextVisible", transitions);
        go_to_state(top ? L"TopMode" : L"LeftMode", transitions);
        if (!Template())
        {
            if (auto inner = GetTemplateChild(L"InnerHeaderGrid").try_as<Controls::Grid>())
            {
                auto inset = top ? 12. : 16.;
                inner.Margin({ inset, 0, inset, 0 });
                inner.Height(collapsed ? 0. : 40.);
            }
            if (auto label = GetTemplateChild(L"HeaderText").try_as<Controls::TextBlock>())
            {
                auto wasHidden = label.Visibility() == Xaml::Visibility::Collapsed;
                label.Visibility(collapsed ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
                if (wasHidden && !collapsed && transitions && host() && host()->composition)
                {
                    auto target = node(label).GetVisualInternal();
                    auto compositor = target.Compositor();
                    auto fade = compositor.CreateScalarKeyFrameAnimation();
                    fade.InsertKeyFrame(0, 0);
                    fade.InsertKeyFrame(.5f, 0);
                    fade.InsertKeyFrame(1, 1, compositor.CreateCubicBezierEasingFunction({ 0, .35f }, { .15f, 1 }));
                    fade.Duration(std::chrono::milliseconds(200));
                    target.StartAnimation(L"Opacity", fade);
                }
            }
        }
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

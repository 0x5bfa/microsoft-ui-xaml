// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/CommandBarFlyoutCommandBar/CommandBarFlyoutCommandBar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CommandBarFlyout/CommandBarFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/CommandBarFlyoutCommandBarAutomationProperties/CommandBarFlyoutCommandBarAutomationProperties.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CommandBar/CommandBarOverflowPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.h"
#include "Controls.Primitives.CommandBarFlyoutCommandBarTemplateSettings.mux.g.h"
#include <winrt/Windows.UI.ViewManagement.h>

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;
    using Controls::implementation::bar_resource;
    using Bar = CommandBarFlyoutCommandBar;
    using AP = Automation::AutomationProperties;
    using ControlType = Automation::Peers::AutomationControlType;
    using BackdropTarget = UI::Composition::ICompositionSupportsSystemBackdrop;

    namespace
    {
        bool focusable(Xaml::UIElement const& item)
        {
            auto control = item.try_as<Controls::Control>();
            return control && control.Visibility() == Xaml::Visibility::Visible &&
                (control.IsEnabled() || control.AllowFocusWhenDisabled()) &&
                (!control.try_as<Controls::AppBarSeparator>() || control.IsTabStop());
        }

        void clear_item(Xaml::UIElement const& item)
        {
            using Source = Xaml::implementation::DependencyObject::Source;
            auto& node = Xaml::implementation::UIElement::node(item);
            for (auto const& key : { Xaml::UIElement::IsTabStopProperty(), AP::AutomationControlTypeProperty(),
                AP::LocalizedControlTypeProperty() })
                node.update(descriptor(key), Source::Template, std::nullopt);
        }
    }

    Bar::CommandBarFlyoutCommandBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Primitives::CommandBarFlyoutCommandBar>())));
        initialize(DefaultStyleResourceUriDescriptor, Controls::implementation::bar_style_uri());
        initialize(DefaultLabelPositionDescriptor, box_value(CommandBarDefaultLabelPosition::Collapsed));
        initialize(MaxWidthDescriptor, box_value(440.));
        initialize(descriptor(AP::AutomationControlTypeProperty()), box_value(ControlType::Menu));
        initialize(descriptor(AP::LocalizedControlTypeProperty()),
            box_value(bar_resource(L"CommandBarFlyoutCommandBarLocalizedControlType", L"menu")));
        (void)CommandBarFlyoutCommandBarAutomationProperties::ControlTypeProperty();
    }

    Bar::~CommandBarFlyoutCommandBar()
    {
        try { disconnect_backdrop(); }
        catch (hresult_error const&) { /* The compositor has shut down. */ }
    }

    Object Bar::initial(Property const& key)
    {
        // The fallback visual hosts both regions in one overlay for hit testing.
        // Only the primary row contributes to the command bar's own height.
        if (&key == &ActualHeightDescriptor && !detached && !Template())
        {
            if (auto grid = visual.get().try_as<Controls::Grid>(); grid && grid.RowDefinitions().Size() == 2)
                return box_value(grid.RowDefinitions().GetAt(expandingUp ? 1 : 0).ActualHeight());
        }
        if (&key == &FlyoutTemplateSettingsDescriptor)
        {
            auto data = make<CommandBarFlyoutCommandBarTemplateSettings>();
            initialize(key, data);
            return data;
        }
        return Base::initial(key);
    }

    Xaml::UIElement Bar::default_content()
    {
        if (auto current = visual.get()) return current;
        auto grid = Base::default_content().as<Controls::Grid>();
        for (int i = 0; i < 2; ++i)
        {
            Controls::RowDefinition row;
            row.Height({ 1, GridUnitType::Auto });
            grid.RowDefinitions().Append(row);
        }
        auto menu = overflow_view();
        Controls::Grid::SetRow(menu, 1);
        Controls::Grid::SetColumnSpan(menu, 3);
        menu.Visibility(IsOpen() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        grid.Children().Append(menu);

        grid.CornerRadius({ 8, 8, 8, 8 });
        return grid;
    }

    void Bar::OnApplyTemplate()
    {
        Base::OnApplyTemplate();
        if (!Template())
        {
            if (auto button = more.get())
            {
                button.Width(44);
                button.Margin({ 0, 3, 0, 3 });
            }
        }
        if (auto frame = wrapper.get())
            if (auto grid = visual.get().try_as<Controls::Grid>()) frame.CornerRadius(grid.CornerRadius());
        if (auto menu = secondaryView.get())
            menu.Visibility(IsOpen() && hasSecondary ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        update_backdrop_brush();
        update_state(false);
    }

    void Bar::OnOpened(Object const& args)
    {
        if (auto flyout = owner.get(); flyout && flyout.IsOpen())
        {
            flyout.ShowMode(FlyoutShowMode::Standard);
            get_self<Controls::implementation::CommandBarFlyout>(flyout)->mode = FlyoutShowMode::Standard;
        }
        Base::OnOpened(args);
    }

    bool Bar::allow_collapse()
    {
        auto flyout = owner.get();
        return releasing || !flyout || !flyout.AlwaysExpanded();
    }

    bool Bar::overflow_button(bool automatic)
    {
        return hasPrimary && allow_collapse() && Base::overflow_button(automatic);
    }

    void Bar::OnClosing(Object const& args)
    {
        Base::OnClosing(args);
        if (!allow_collapse() && !IsOpen()) IsOpen(true);
    }

    void Bar::executed(bool secondary)
    {
        if (auto flyout = owner.get())
        {
            if (secondary) flyout.Hide();
            else if (allow_collapse()) IsOpen(false);
        }
        else Base::executed(secondary);
    }

    void Bar::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!args.Handled() && args.Key() == Key::Escape)
        {
            if (auto flyout = owner.get())
            {
                flyout.Hide();
                args.Handled(true);
            }
        }
        Base::OnKeyDown(args);
    }

    void Bar::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        Base::OnGotFocus(args);
        if (auto item = args.OriginalSource().try_as<Visual>(); item && item != self()) refresh();
    }

    void Bar::update_flow(Visual const& from, Visual const& to)
    {
        auto before = flowFrom.get(), after = flowTo.get();
        if (before == from && after == to) return;
        uint32_t index{};
        if (before && after)
        {
            if (auto list = AP::GetFlowsTo(before); list.IndexOf(after, index)) list.RemoveAt(index);
            if (auto list = AP::GetFlowsFrom(after); list.IndexOf(before, index)) list.RemoveAt(index);
        }
        flowFrom = from;
        flowTo = to;
        if (from && to)
        {
            AP::GetFlowsTo(from).Append(to);
            AP::GetFlowsFrom(to).Append(from);
        }
    }

    void Bar::prepared(Commands const& primary, Commands const& secondary)
    {
        if (releasing) return;
        Base::prepared(primary, secondary);
        if (!Template())
        {
            if (auto strip = primaryView.get())
            {
                strip.Margin({ 3, 3, showMore ? 0. : 3., 3 });
                strip.Visibility(hasPrimary ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            }
        }
        auto focused = host() ? host()->focused.get() : nullptr;
        Visuals first, second, all;
        for (auto const& item : primary)
        {
            auto target = item.as<Visual>();
            all.push_back(target);
            if (focusable(target)) first.push_back(target);
        }
        if (auto button = more.get(); showMore && focusable(button)) first.push_back(button);
        for (auto const& item : secondary)
        {
            auto target = item.as<Visual>();
            all.push_back(target);
            if (focusable(target)) second.push_back(target);
        }
        if (!IsOpen() || first.empty() || second.empty()) update_flow(nullptr, nullptr);
        else update_flow(first.back(), second.front());

        auto tab_stop = [&](Visuals const& items)
        {
            auto focus = std::find(items.begin(), items.end(), focused);
            for (auto const& item : items)
                node(item).update(IsTabStopDescriptor, Source::Template,
                    box_value(item == (focus == items.end() ? items.front() : *focus)));
        };
        tab_stop(first);
        tab_stop(second);

        bool changed = managed.size() != all.size();
        for (size_t i = 0; i < managed.size(); ++i)
        {
            auto old = managed[i].get();
            if (i >= all.size() || all[i] != old) changed = true;
            if (old && std::find(all.begin(), all.end(), old) == all.end()) clear_item(old);
        }

        bool labels = flyoutLabels.value_or(false);
        go_to_state(labels ? L"HasPrimaryLabels" : L"NoPrimaryLabels", false);
        for (auto const& item : all)
        {
            if (auto control = item.try_as<Controls::Control>())
            {
                bool primaryLabel = labels && !item.as<Controls::ICommandBarElement>().IsInOverflow();
                Xaml::VisualStateManager::GoToState(control, primaryLabel ? L"HasPrimaryLabels" : L"NoPrimaryLabels", false);
            }
        }
        if (!changed) return;
        managed.clear();
        checked.clear();
        unchecked.clear();
        auto normal = bar_resource(L"CommandBarFlyoutAppBarButtonLocalizedControlType", L"menu item");
        auto toggle = bar_resource(L"CommandBarFlyoutAppBarToggleButtonLocalizedControlType", L"toggle menu item");
        for (auto const& item : all)
        {
            managed.emplace_back(item);
            auto check = item.try_as<Controls::AppBarToggleButton>();
            if (!check && !item.try_as<Controls::AppBarButton>()) continue;
            auto& child = node(item);
            child.update(descriptor(AP::AutomationControlTypeProperty()), Source::Template, box_value(ControlType::MenuItem));
            child.update(descriptor(AP::LocalizedControlTypeProperty()), Source::Template, box_value(check ? toggle : normal));
            if (check)
            {
                auto changedCheck = [weak = get_weak()](Object const& sender, Xaml::RoutedEventArgs const&)
                {
                    if (auto bar = weak.get(); bar && !bar->releasing && sender.as<Controls::ICommandBarElement>().IsInOverflow())
                        if (auto flyout = bar->owner.get(); flyout && flyout.IsOpen()) flyout.Hide();
                };
                checked.push_back(check.Checked(auto_revoke, changedCheck));
                unchecked.push_back(check.Unchecked(auto_revoke, changedCheck));
            }
        }
    }

    void Bar::release_commands()
    {
        releasing = true;
        update_flow(nullptr, nullptr);
        checked.clear();
        unchecked.clear();
        if (auto story = active.get()) story.Stop();
        active.set(nullptr);
        if (IsOpen()) IsOpen(false);
        reset_presenters();
        for (auto const& weak : managed)
            if (auto item = weak.get()) clear_item(item);
        managed.clear();
        PrimaryCommands().Clear();
        SecondaryCommands().Clear();
        owner = {};
        wrapper = {};
        disconnect_backdrop();
    }

    void Bar::update_state(bool transitions)
    {
        Base::update_state(transitions);
        if (!applied) return;
        bool expanded = IsOpen() && hasSecondary;
        if (auto menu = secondaryView.get())
            menu.Visibility(expanded ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (expanded)
        {
            go_to_state(expandingUp ? L"ExpandedUp" : L"ExpandedDown", transitions);
            go_to_state(expandingUp && hasPrimary ? L"NoOuterOverflowContentRootShadow" : L"OuterOverflowContentRootShadow", transitions);
            go_to_state(expandingUp ?
                (hasPrimary ? L"ExpandedUpWithPrimaryCommands" : L"ExpandedUpWithoutPrimaryCommands") :
                (hasPrimary ? L"ExpandedDownWithPrimaryCommands" : L"ExpandedDownWithoutPrimaryCommands"), transitions);
        }
        else
        {
            go_to_state(L"NoOuterOverflowContentRootShadow", transitions);
            go_to_state(L"Default", transitions);
            go_to_state(L"Collapsed", transitions);
        }
    }

    void Bar::update_settings(Size const& primary)
    {
        auto data = get_self<CommandBarFlyoutCommandBarTemplateSettings>(FlyoutTemplateSettings());
        auto set = [data](Property const& key, double value) { data->update(key, Source::Inherited, box_value(value)); };
        double collapsed = std::min(MaxWidth(), double(primary.Width));
        auto expanded = std::min(MaxWidth(), std::max(collapsed, double(overflowSize.Width)));
        if (!collapsed) collapsed = expanded;
        double delta = collapsed - expanded;
        double height = overflowSize.Height;
        set(data->ExpandedWidthDescriptor, expanded);
        set(data->CurrentWidthDescriptor, IsOpen() ? expanded : collapsed);
        set(data->WidthExpansionDeltaDescriptor, delta);
        set(data->WidthExpansionAnimationStartPositionDescriptor, -delta / 2);
        set(data->WidthExpansionAnimationEndPositionDescriptor, -delta);
        set(data->WidthExpansionMoreButtonAnimationStartPositionDescriptor, delta / 2);
        set(data->WidthExpansionMoreButtonAnimationEndPositionDescriptor, delta);
        set(data->ExpandUpOverflowVerticalPositionDescriptor, -height);
        set(data->ExpandDownOverflowVerticalPositionDescriptor, hasPrimary ? primary.Height : 0);
        set(data->ExpandUpAnimationStartPositionDescriptor, height / 2);
        set(data->ExpandUpAnimationEndPositionDescriptor, 0);
        set(data->ExpandUpAnimationHoldPositionDescriptor, height);
        set(data->ExpandDownAnimationStartPositionDescriptor, -height / 2);
        set(data->ExpandDownAnimationEndPositionDescriptor, 0);
        set(data->ExpandDownAnimationHoldPositionDescriptor, -height);
        set(data->OpenAnimationStartPositionDescriptor, IsOpen() ? -expanded / 2 : delta - collapsed / 2);
        set(data->OpenAnimationEndPositionDescriptor, IsOpen() ? 0 : delta);
        set(data->CloseAnimationEndPositionDescriptor, -expanded);
        data->update(data->ContentClipRectDescriptor, Source::Inherited, box_value(Rect{ 0, 0, float(expanded), primary.Height }));
        data->update(data->OverflowContentClipRectDescriptor, Source::Inherited,
            box_value(hasSecondary ? Rect{ 0, 0, float(expanded), overflowSize.Height + 2 } : Rect{}));
    }

    Bar::Size Bar::MeasureOverride(Size const& available)
    {
        auto result = Base::MeasureOverride(available);
        auto primary = primaryView.get();
        auto size = primary ? primary.DesiredSize() : Size{};
        if (auto button = more.get(); button && showMore)
        {
            size.Width += button.DesiredSize().Width;
            size.Height = std::max(size.Height, button.DesiredSize().Height);
        }
        if (!hasPrimary) size = {};
        update_settings(size);
        if (!Template())
        {
            result.Width = float(FlyoutTemplateSettings().CurrentWidth());
            result.Height = size.Height + (IsOpen() && hasSecondary ? overflowSize.Height : 0);
        }
        return result;
    }

    Bar::Size Bar::ArrangeOverride(Size const& size)
    {
        auto flyout = owner.get();
        auto target = flyout ? flyout.Target() : nullptr;
        bool up = target && IsOpen() && absolute().Y + size.Height <= node(target).absolute().Y + 1;
        if (up != expandingUp)
        {
            expandingUp = up;
            update_state(false);
        }
        if (!Template())
        {
            if (auto grid = visual.get().try_as<Controls::Grid>())
                for (auto const& child : grid.Children())
                    Controls::Grid::SetRow(child.as<Element>(), (child == secondaryView.get()) != expandingUp ? 1 : 0);
            if (auto child = visual.get()) child.Arrange({ 0, 0, size.Width, size.Height });
            return size;
        }
        return Base::ArrangeOverride(size);
    }

    Bar::Story Bar::animation(bool opening)
    {
        if (!DispatcherQueue() || !host() || !host()->composition || !winrt::Windows::UI::ViewManagement::UISettings().AnimationsEnabled())
            return nullptr;
        auto key = opening ? L"OpeningOpacityStoryboard" : L"ClosingOpacityStoryboard";
        if (auto story = GetTemplateChild(key).try_as<Story>()) return story;
        if (auto story = GetTemplateChild(opening ? L"OpeningStoryboard" : L"ClosingStoryboard").try_as<Story>()) return story;
        if (Template()) return nullptr;

        using namespace Media::Animation;
        using namespace std::chrono_literals;
        Story story;
        DoubleAnimationUsingKeyFrames fade;
        DiscreteDoubleKeyFrame start;
        start.KeyTime({ 0ms });
        start.Value(opening ? 0 : 1);
        fade.KeyFrames().Append(start);
        LinearDoubleKeyFrame end;
        end.KeyTime({ 83ms });
        end.Value(opening ? 1 : 0);
        fade.KeyFrames().Append(end);
        Story::SetTarget(fade, visual.get());
        Story::SetTargetProperty(fade, L"Opacity");
        story.Children().Append(fade);
        return story;
    }

    void Bar::play(Story const& story)
    {
        if (auto previous = active.get()) previous.Stop();
        active.set(story);
        get_self<Media::Animation::implementation::Storyboard>(story)->begin(visual.get().try_as<Element>());
    }

    void Bar::changing_root(bool connectedToRoot)
    {
        if (!connectedToRoot) disconnect_backdrop();
        Base::changing_root(connectedToRoot);
    }

    void Bar::update_backdrop_brush()
    {
        if (auto menu = secondaryView.get(); menu && !menu.Template())
            node(menu).update(BackgroundDescriptor, Source::Template, SystemBackdrop() ?
                std::optional<Object>{ Media::SolidColorBrush({ 0, 0, 0, 0 }) } : std::nullopt);
    }

    void Bar::replaced(Property const& key, Object const& old, Object const& next)
    {
        Base::replaced(key, old, next);
        if (&key == &SystemBackdropDescriptor)
        {
            disconnect_backdrop();
            update_backdrop_brush();
            connect_backdrop();
        }
    }

    void Bar::disconnect_backdrop()
    {
        auto before = connected.get();
        connected = {};
        auto first = std::exchange(primaryLink, nullptr);
        auto second = std::exchange(overflowLink, nullptr);
        for (auto const& link : { first, second })
        {
            if (!link) continue;
            if (before) before.as<Media::ISystemBackdropOverrides>().OnTargetDisconnected(link.as<BackdropTarget>());
            link.Close();
        }
    }

    void Bar::connect_backdrop()
    {
        if (primaryLink || !host() || !host()->composition || !XamlRoot()) return;
        auto backdrop = SystemBackdrop();
        if (!backdrop) return;
        auto callbacks = backdrop.as<Media::ISystemBackdropOverrides>();
        auto compositor = host()->composition.Compositor();
        connected = backdrop;
        try
        {
            primaryLink = Link::Create(compositor);
            callbacks.OnTargetConnected(primaryLink.as<BackdropTarget>(), XamlRoot());
            if (!primaryLink || connected.get() != backdrop) return;
            overflowLink = Link::Create(compositor);
            callbacks.OnTargetConnected(overflowLink.as<BackdropTarget>(), XamlRoot());
        }
        catch (...)
        {
            disconnect_backdrop();
            throw;
        }
    }

    void Bar::paint(Surface& surface, Rect const& area, double opacity)
    {
        if (surface.container)
        {
            connect_backdrop();
            auto place = [&](Link const& link, float y, float height)
            {
                if (!link || height <= 0) return;
                auto placement = link.PlacementVisual();
                placement.Size({ area.Width, height });
                placement.Offset({ 0, y, 0 });
                placement.Opacity(float(opacity));
                surface.container.Children().InsertAtBottom(placement);
            };
            float menu = IsOpen() && hasSecondary ? overflowSize.Height : 0;
            float primary = std::max(0.f, area.Height - menu);
            place(primaryLink, expandingUp ? menu : 0, primary);
            place(overflowLink, expandingUp ? 0 : primary, menu);
        }
        if (!primaryLink && !Template() && !Background())
        {
            using Color = winrt::Windows::UI::Color;
            surface.fill(area, Media::SolidColorBrush(ActualTheme() == Xaml::ElementTheme::Dark ?
                Color{ 255, 32, 32, 32 } : Color{ 255, 252, 252, 252 }), opacity);
        }
        Base::paint(surface, area, opacity);
    }

    bool CommandBarFlyoutCommandBar::hosted_in_flyout() { return !!owner.get(); }
}

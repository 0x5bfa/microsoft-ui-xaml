// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarButton/AppBarButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarSeparator/AppBarSeparator.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarToggleButton/AppBarToggleButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CommandBar/CommandBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CommandBarOverflowPresenter/CommandBarOverflowPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CommandBar/DynamicOverflowItemsChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "Controls.AppBarElementContainer.mux.g.h"
#include "Controls.Primitives.CommandBarTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    namespace
    {
        namespace wc = winrt::Windows::Foundation::Collections;
        using Item = Controls::ICommandBarElement;
        using Commands = CommandBar::Commands;
        using AP = Automation::AutomationProperties;
        using Position = CommandBarDefaultLabelPosition;
        using Change = wc::CollectionChange;
        using Source = Xaml::implementation::DependencyObject::Source;
        using Node = Xaml::implementation::UIElement;
        using Handler = wc::VectorChangedEventHandler<Item>;

        // Preserve the exact mutation kind and index. The internal change hook
        // synchronizes both presenters before the public vector notification.
        struct CommandVector;
        using Storage = TrackedVector<CommandVector, Item, implements<CommandVector, wc::IVector<Item>,
            wc::IIterable<Item>, wc::IObservableVector<Item>, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;
        struct CommandVector : Storage
        {
            event_token VectorChanged(Handler const& handler) { return events.add(handler); }
            void VectorChanged(event_token const& token) noexcept { events.remove(token); }
            void SetAt(uint32_t i, Item const& value) { Storage::SetAt(i, value); notify(Change::ItemChanged, i); }
            void InsertAt(uint32_t i, Item const& value) { Storage::InsertAt(i, value); notify(Change::ItemInserted, i); }
            void Append(Item const& value) { InsertAt(Size(), value); }
            void RemoveAt(uint32_t i) { Storage::RemoveAt(i); notify(Change::ItemRemoved, i); }
            void RemoveAtEnd() { RemoveAt(Size() - 1); }
            void Clear() { Storage::Clear(); notify(Change::Reset, 0); }
            void ReplaceAll(array_view<Item const> values) { Storage::ReplaceAll(values); notify(Change::Reset, 0); }

        private:
            CollectionEvent<Handler> events{ tracking };
            void notify(Change change, uint32_t index)
            {
                events.notify(get_strong().as<wc::IObservableVector<Item>>(), make<VectorChangeArgs>(change, index));
            }
        };

        Commands snapshot(CommandBar::List const& list)
        {
            return get_self<CommandVector>(list)->snapshot();
        }

        bool visible(Item const& item)
        {
            return item.as<Xaml::UIElement>().Visibility() == Xaml::Visibility::Visible;
        }

        bool separator(Item const& item) { return !!item.try_as<Controls::AppBarSeparator>(); }
        bool button(Item const& item) { return !!item.try_as<Controls::AppBarButton>() || !!item.try_as<Controls::AppBarToggleButton>(); }
        bool includes(Commands const& list, Item const& item) { return std::find(list.begin(), list.end(), item) != list.end(); }

        void overflow_flag(Item const& item, bool overflow)
        {
            Property const* key{};
            if (item.try_as<Controls::AppBarButton>()) key = &AppBarButton::IsInOverflowDescriptor;
            else if (item.try_as<Controls::AppBarToggleButton>()) key = &AppBarToggleButton::IsInOverflowDescriptor;
            else if (separator(item)) key = &AppBarSeparator::IsInOverflowDescriptor;
            else if (item.try_as<Controls::AppBarElementContainer>()) key = &AppBarElementContainer::IsInOverflowDescriptor;
            if (key && item.IsInOverflow() != overflow)
                Node::node(item.as<Xaml::UIElement>()).update(*key, Source::Inherited, box_value(overflow));
        }

        template<class F>
        void with_button(Item const& item, F fn)
        {
            if (auto normal = item.try_as<Controls::AppBarButton>()) fn(*get_self<AppBarButton>(normal));
            else if (auto toggle = item.try_as<Controls::AppBarToggleButton>()) fn(*get_self<AppBarToggleButton>(toggle));
        }

        void set_numbers(Xaml::UIElement const& item, int32_t position, int32_t size)
        {
            auto& node = Node::node(item);
            node.update(descriptor(AP::PositionInSetProperty()), Source::Inherited, position > 0 ?
                std::optional<Object>{ box_value(position) } : std::nullopt);
            node.update(descriptor(AP::SizeOfSetProperty()), Source::Inherited, position > 0 ?
                std::optional<Object>{ box_value(size) } : std::nullopt);
        }

        bool matches(Controls::ItemsControl const& view, Commands const& next)
        {
            if (!view) return true;
            auto items = view.Items();
            if (items.Size() != next.size()) return false;
            for (uint32_t i = 0; i < items.Size(); ++i)
                if (items.GetAt(i) != next[i]) return false;
            return true;
        }

        void assign(Controls::ItemsControl const& view, Commands const& next)
        {
            if (!view) return;
            std::vector<Object> values(next.begin(), next.end());
            auto source = make<ObjectVector<Object>>();
            source.ReplaceAll(values);
            view.ItemsSource(source);
            view.ApplyTemplate();
        }
    }

    CommandBar::CommandBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::CommandBar>())));
    }

    CommandBar::List CommandBar::make_list(std::function<void(Commands const&, Commands const&)> changed)
    {
        auto list = make_self<CommandVector>();
        list->validate = [](Commands const&, Commands const& next)
        {
            std::set<Item> unique;
            for (auto const& item : next)
                if (!item || !item.try_as<Xaml::UIElement>() || !unique.insert(item).second) throw hresult_invalid_argument();
        };
        list->changed = std::move(changed);
        return list.as<CommandBar::List>();
    }

    Object CommandBar::initial(Property const& key)
    {
        if (&key == &CommandBarTemplateSettingsDescriptor)
        {
            auto data = make<Primitives::implementation::CommandBarTemplateSettings>();
            initialize(key, data);
            return data;
        }
        if (&key == &PrimaryCommandsDescriptor || &key == &SecondaryCommandsDescriptor)
        {
            auto list = make_list([weak = get_weak()](Commands const& old, Commands const& next)
            {
                if (auto bar = weak.get()) bar->commands_changed(old, next);
            });
            initialize(key, list);
            return list;
        }
        if (&key == &TabFocusNavigationDescriptor) return box_value(Input::KeyboardNavigationMode::Once);
        return AppBar::initial(key);
    }

    void CommandBar::commands_changed(Commands const& old, Commands const& next)
    {
        for (auto const& item : old)
        {
            if (includes(next, item)) continue;
            primaryWidths.erase(get_abi(item));
            overflow_flag(item, false);
            with_button(item, [](auto& control)
            {
                control.execute = {};
                control.configure(Position::Bottom, false, false, 0);
                set_numbers(control.self(), -1, -1);
            });
        }
        refresh();
        InvalidateMeasure();
    }

    Xaml::UIElement CommandBar::default_content()
    {
        if (auto current = visual.get()) return current;
        auto row = make_row(true);
        Controls::ItemsControl items;
        items.Name(L"PrimaryItemsControl");
        items.IsTabStop(false);
        Controls::ItemsPanelTemplate panel;
        get_self<ItemsPanelTemplate>(panel)->build = []
        {
            Controls::StackPanel list;
            list.Orientation(Controls::Orientation::Horizontal);
            return list;
        };
        items.ItemsPanel(panel);
        Controls::Grid::SetColumn(items, 1);
        row.Children().InsertAt(1, items);
        return row;
    }

    CommandBar::Presenter CommandBar::overflow_view()
    {
        if (auto view = secondaryView.get()) return view;
        Presenter view;
        view.Name(L"SecondaryItemsControl");
        view.IsTabStop(false);
        if (auto style = CommandBarOverflowPresenterStyle()) view.Style(style);
        get_self<CommandBarOverflowPresenter>(view)->bar = self().as<Controls::CommandBar>();
        secondaryView.set(view);
        return view;
    }

    void CommandBar::OnApplyTemplate()
    {
        AppBar::OnApplyTemplate();
        primaryView = GetTemplateChild(L"PrimaryItemsControl").try_as<Controls::ItemsControl>();
        auto view = GetTemplateChild(L"SecondaryItemsControl").try_as<Presenter>();
        embedded = !!view;
        if (view)
        {
            secondaryView.set(view);
            get_self<CommandBarOverflowPresenter>(view)->bar = self().as<Controls::CommandBar>();
        }
        else overflow_view();
        refresh();
    }

    void CommandBar::reset_presenters()
    {
        present(false);
        if (auto view = primaryView.get()) view.ItemsSource(nullptr);
        if (auto view = secondaryView.get())
        {
            view.ItemsSource(nullptr);
            get_self<CommandBarOverflowPresenter>(view)->bar = {};
        }
        primaryView = {};
        secondaryView.set(nullptr);
        popup.set(nullptr);
        embedded = false;
    }

    void CommandBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) reset_presenters();
        AppBar::replaced(key, old, next);
        if (&key == &CommandBarOverflowPresenterStyleDescriptor)
            if (auto view = secondaryView.get()) view.Style(CommandBarOverflowPresenterStyle());
        if (&key == &DefaultLabelPositionDescriptor || &key == &IsDynamicOverflowEnabledDescriptor ||
            &key == &OverflowButtonVisibilityDescriptor || &key == &ClosedDisplayModeDescriptor || &key == &IsStickyDescriptor)
        {
            if (&key == &DefaultLabelPositionDescriptor) primaryWidths.clear();
            refresh();
            update_state(true);
        }
    }

    void CommandBar::changing_root(bool connected)
    {
        if (!connected)
        {
            close_children();
            present(false);
        }
        AppBar::changing_root(connected);
    }

    void CommandBar::OnOpening(Object const& args)
    {
        AppBar::OnOpening(args);
        if (!IsOpen()) return;
        refresh();
        present(true);
        if (fromButton) focus_command(true, false);
    }

    void CommandBar::close_children()
    {
        for (auto const& list : { PrimaryCommands(), SecondaryCommands() })
            for (auto const& item : snapshot(list))
                if (auto normal = item.try_as<Controls::AppBarButton>())
                    if (auto child = normal.Flyout(); child && child.IsOpen() && child.Target() == normal) child.Hide();
    }

    void CommandBar::OnClosing(Object const& args)
    {
        AppBar::OnClosing(args);
        if (!IsOpen()) close_children();
    }

    void CommandBar::OnClosed(Object const& args)
    {
        // A Closed handler may immediately reopen the bar.
        present(false);
        refresh();
        AppBar::OnClosed(args);
    }

    void CommandBar::toggle_expansion()
    {
        if (IsOpen() && !allow_collapse()) return;
        fromButton = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ fromButton };
        AppBar::toggle_expansion();
    }

    void CommandBar::executed(bool) { IsOpen(false); }

    bool CommandBar::overflow_button(bool automatic)
    {
        auto visibility = OverflowButtonVisibility();
        return visibility == CommandBarOverflowButtonVisibility::Visible ||
            (visibility == CommandBarOverflowButtonVisibility::Auto && automatic);
    }

    void CommandBar::set_more_visibility(bool visibleButton)
    {
        showMore = visibleButton;
        auto visibility = visibleButton ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
        auto data = get_self<Primitives::implementation::CommandBarTemplateSettings>(CommandBarTemplateSettings());
        data->update(data->EffectiveOverflowButtonVisibilityDescriptor, Source::Inherited, box_value(visibility));
        if (auto button = more.get())
            node(button).update(VisibilityDescriptor, Source::Template, box_value(visibility));
    }

    CommandBar::Commands CommandBar::choose_overflow(Commands const& commands, double available)
    {
        if (!IsDynamicOverflowEnabled() || !std::isfinite(available)) return {};
        std::vector<double> widths(commands.size());
        std::map<int32_t, std::vector<size_t>> groups;
        std::vector<size_t> unordered;
        double required{};
        for (size_t i = 0; i < commands.size(); ++i)
        {
            auto const& item = commands[i];
            if (!visible(item)) continue;
            auto child = item.as<Visual>();
            auto& width = primaryWidths[get_abi(item)];
            // Preserve a primary measurement when an item uses the wider
            // overflow template. Do not move it back just to measure it.
            if (!item.IsInOverflow() || width == 0)
            {
                child.Measure({ INFINITY, INFINITY });
                width = child.DesiredSize().Width;
            }
            required += widths[i] = width;
            auto order = item.DynamicOverflowOrder();
            if (order > 0) groups[order].push_back(i);
            else if (order == 0 && !separator(item)) unordered.push_back(i);
        }
        if (required <= available) return {};
        std::vector<bool> moved(commands.size());
        auto move = [&](size_t i)
        {
            if (!moved[i]) required -= widths[i];
            moved[i] = true;
        };
        auto separators = [&]
        {
            // Keep a delimiter with the adjacent group when it would be at
            // the edge of the strip or next to another delimiter.
            std::optional<size_t> last;
            bool found{};
            for (size_t i = 0; i < commands.size(); ++i)
            {
                if (moved[i] || !visible(commands[i])) continue;
                if (!separator(commands[i])) { found = true; last.reset(); }
                else if (!found || last) move(i);
                else last = i;
            }
            if (last) move(*last);
        };
        for (auto const& group : groups)
        {
            if (required <= available) break;
            for (auto index : group.second) move(index);
            separators();
        }
        for (auto it = unordered.rbegin(); it != unordered.rend() && required > available; ++it)
        {
            move(*it);
            separators();
        }
        Commands result;
        for (size_t i = 0; i < commands.size(); ++i)
            if (moved[i]) result.push_back(commands[i]);
        return result;
    }

    void CommandBar::populate(Commands const& primary, Commands const& secondary, bool menu)
    {
        auto const& commands = menu ? secondary : primary;
        int32_t count{};
        bool icons{}, toggles{};
        double width{};
        for (auto const& item : commands)
        {
            if (!visible(item) || !button(item)) continue;
            ++count;
            if (!menu) continue;
            toggles |= !!item.try_as<Controls::AppBarToggleButton>();
            with_button(item, [&](auto& value)
            {
                icons |= !!value.Icon();
                width = std::max(width, value.accelerator_width());
            });
        }
        if (!menu && showMore) ++count;
        int32_t index{};
        for (auto const& item : commands)
        {
            overflow_flag(item, menu);
            if (!menu && item.IsCompact() == IsOpen()) item.IsCompact(!IsOpen());
            with_button(item, [&](auto& value)
            {
                value.configure(DefaultLabelPosition(), icons, toggles, width, flyoutLabels);
                value.execute = [weak = get_weak(), menu]
                {
                    if (auto owner = weak.get()) owner->executed(menu);
                };
                set_numbers(value.self(), visible(item) ? ++index : -1, count);
            });
        }
        if (!menu)
            if (auto buttonPart = more.get()) set_numbers(buttonPart, showMore ? count : -1, count);
    }

    void CommandBar::prepared(Commands const& primary, Commands const& secondary)
    {
        auto strip = primaryView.get();
        auto menu = secondaryView.get();
        if (matches(strip, primary) && matches(menu, secondary)) return;

        // A command can move in either direction in one edit. Detach both
        // old sets before any container adopts a transferred visual.
        auto focus = host() ? host()->focused.get() : nullptr;
        bool restore = focus && (contains(focus) || (menu && get_self<CommandBarOverflowPresenter>(menu)->IsLoaded() &&
            focus.try_as<Controls::ICommandBarElement>() && focus.as<Controls::ICommandBarElement>().IsInOverflow()));
        if (strip) strip.ItemsSource(nullptr);
        if (menu) menu.ItemsSource(nullptr);
        assign(strip, primary);
        assign(menu, secondary);
        if (restore && focus.XamlRoot() && focus.XamlRoot() == XamlRoot()) focus.Focus(Xaml::FocusState::Programmatic);
    }

    void CommandBar::refresh()
    {
        if (refreshing) { pendingRefresh = true; return; }
        refreshing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ refreshing };
        do
        {
            pendingRefresh = false;
            auto all = snapshot(PrimaryCommands());
            auto extra = snapshot(SecondaryCommands());
            bool bottom{}, tall{}, labeled{};
            Commands previous;
            for (auto const& item : all)
            {
                if (item.IsInOverflow()) previous.push_back(item);
                if (!visible(item)) continue;
                if (!button(item)) { tall |= !separator(item); continue; }
                with_button(item, [&](auto& value)
                {
                    if (value.LabelPosition() == CommandBarLabelPosition::Default && !value.Label().empty())
                    {
                        labeled = true;
                        bottom |= DefaultLabelPosition() == Position::Bottom;
                        tall |= DefaultLabelPosition() == Position::Right;
                    }
                });
            }
            flyoutLabels = hosted_in_flyout() ? std::optional<bool>{ labeled } : std::nullopt;
            for (auto const& item : all)
                if (!item.IsInOverflow())
                    with_button(item, [&](auto& value)
                    {
                        value.configure(DefaultLabelPosition(), false, false, 0, flyoutLabels);
                    });
            hasBottomLabel = bottom;
            customHeight = tall;
            hasPrimary = !all.empty();
            bool automatic = !extra.empty() || (!hosted_in_flyout() && (bottom || ClosedDisplayMode() != AppBarClosedDisplayMode::Compact ||
                (contentHeight > compactHeight && !tall && (contentHeight - compactHeight) * RasterizationScale() >= .5)));
            auto automaticMore = overflow_button(automatic);
            double room = lastWidth;
            if (auto strip = primaryView.get())
            {
                auto margin = strip.Margin();
                room -= margin.Left + margin.Right;
            }
            double ellipsis = hosted_in_flyout() ? 44 : 48;
            if (auto buttonPart = more.get(); buttonPart && buttonPart.DesiredSize().Width > 0)
                ellipsis = buttonPart.DesiredSize().Width;
            if (automaticMore) room -= ellipsis;
            auto moved = choose_overflow(all, std::max(0., room));
            if (!automaticMore && !moved.empty() && overflow_button(true))
                moved = choose_overflow(all, std::max(0., room - ellipsis));
            if (pendingRefresh) continue;

            if (previous != moved)
            {
                bool adding = std::any_of(moved.begin(), moved.end(), [&](auto const& item) { return !includes(previous, item); });
                using Event = winrt::Windows::Foundation::TypedEventHandler<Controls::CommandBar, Controls::DynamicOverflowItemsChangingEventArgs>;
                auto action = adding ? CommandBarDynamicOverflowAction::AddingToOverflow : CommandBarDynamicOverflowAction::RemovingFromOverflow;
                raise<Event>(L"Microsoft.UI.Xaml.Controls.CommandBar.DynamicOverflowItemsChanging",
                    self().as<Controls::CommandBar>(), make<DynamicOverflowItemsChangingEventArgs>(action));
                if (pendingRefresh) continue;
            }
            Commands strip;
            for (auto const& item : all) if (!includes(moved, item)) strip.push_back(item);
            Commands menu = moved;
            if (!moved.empty() && std::any_of(extra.begin(), extra.end(), visible))
            {
                if (!divider.get()) divider.set(Controls::AppBarSeparator{});
                menu.push_back(divider.get().as<Item>());
            }
            menu.insert(menu.end(), extra.begin(), extra.end());
            hasPrimary = !strip.empty();
            hasSecondary = !menu.empty();
            set_more_visibility(overflow_button(automatic || hasSecondary));
            populate(strip, menu, false);
            populate(strip, menu, true);
            if (pendingRefresh) continue;
            if (applied)
            {
                prepared(strip, menu);
                go_to_state(hasSecondary ? (hasPrimary ? L"BothCommands" : L"SecondaryCommandsOnly") : L"PrimaryCommandsOnly", false);
                if (!pendingRefresh && IsOpen() && IsLoaded()) present(true);
            }
        } while (pendingRefresh);
    }

    void CommandBar::present(bool open)
    {
        auto menu = secondaryView.get();
        if (!menu) return;
        bool show = open && hasSecondary;
        if (embedded || hosted_in_flyout())
        {
            menu.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            return;
        }
        auto flyout = popup.get();
        if (!show || !host() || host()->closing)
        {
            if (flyout)
            {
                hiding = true;
                struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ hiding };
                if (flyout.IsOpen()) flyout.Hide();
                flyout.OverlayInputPassThroughElement(nullptr);
            }
            return;
        }
        if (!flyout)
        {
            flyout = Controls::Flyout();
            flyout.Content(menu);
            flyout.Closed([weak = get_weak()](auto const&, auto const&)
            {
                if (auto bar = weak.get(); bar && !bar->hiding && bar->IsOpen()) bar->IsOpen(false);
            });
            popup.set(flyout);
        }
        flyout.OverlayInputPassThroughElement(IsSticky() ? XamlRoot().Content() : self());
        if (flyout.IsOpen()) return;
        menu.FlowDirection(FlowDirection());
        menu.RequestedTheme(ActualTheme());
        menu.DataContext(DataContext());
        bool left = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        using Placement = Primitives::FlyoutPlacementMode;
        Primitives::FlyoutShowOptions options;
        options.ShowMode(Primitives::FlyoutShowMode::Transient);
        options.Placement(opens_up() ? (left ? Placement::TopEdgeAlignedLeft : Placement::TopEdgeAlignedRight) :
            (left ? Placement::BottomEdgeAlignedLeft : Placement::BottomEdgeAlignedRight));
        flyout.ShowAt(element(), options);
    }

    void CommandBar::set_overflow_metrics(Size const& available)
    {
        auto menu = secondaryView.get();
        if (!menu) return;
        auto extent = XamlRoot() ? XamlRoot().Size() : available;
        bool touch{};
        if (auto surface = host())
            for (auto const& entry : surface->pointers)
                if (auto pointer = entry.second->pointer)
                    touch |= pointer.PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        auto dimension = [&](hstring const& name, double fallback)
        {
            auto value = resource(name);
            return value ? unbox_value_or<double>(*value, fallback) : fallback;
        };
        auto maxWidth = dimension(L"CommandBarOverflowMaxWidth", 480);
        bool full = !hosted_in_flyout() && extent.Width > 0 && extent.Width <= maxWidth;
        auto minWidth = full ? extent.Width : touch ? dimension(L"CommandBarOverflowTouchMinWidth", 240) :
            dimension(L"CommandBarOverflowMinWidth", 160);
        if (full) maxWidth = minWidth;
        if (hosted_in_flyout())
        {
            maxWidth = std::min(maxWidth, MaxWidth());
            minWidth = std::min(minWidth, maxWidth);
        }
        auto maxHeight = std::isfinite(extent.Height) ? extent.Height * .5 : dimension(L"CommandBarOverflowMaxHeight", 198);
        auto view = get_self<CommandBarOverflowPresenter>(menu);
        view->update(MinWidthDescriptor, Source::Inherited, box_value(minWidth));
        view->update(MaxWidthDescriptor, Source::Inherited, box_value(maxWidth));
        view->update(MaxHeightDescriptor, Source::Inherited, box_value(maxHeight));
        if (hasSecondary && menu.Visibility() == Xaml::Visibility::Visible)
        {
            menu.Measure({ float(maxWidth), float(maxHeight) });
            overflowSize = menu.DesiredSize();
        }
        else if (!hasSecondary) overflowSize = {};
        view->display_mode(full, opens_up());
        auto data = get_self<Primitives::implementation::CommandBarTemplateSettings>(CommandBarTemplateSettings());
        auto set = [data](Property const& key, double value) { data->update(key, Source::Inherited, box_value(value)); };
        auto appBar = TemplateSettings();
        auto height = overflowSize.Height;
        set(data->ContentHeightDescriptor, contentHeight);
        set(data->OverflowContentMinWidthDescriptor, minWidth);
        set(data->OverflowContentMaxWidthDescriptor, maxWidth);
        set(data->OverflowContentMaxHeightDescriptor, maxHeight);
        set(data->OverflowContentHeightDescriptor, height);
        set(data->NegativeOverflowContentHeightDescriptor, -height);
        set(data->OverflowContentCompactYTranslationDescriptor, appBar.CompactVerticalDelta() - height);
        set(data->OverflowContentMinimalYTranslationDescriptor, appBar.MinimalVerticalDelta() - height);
        set(data->OverflowContentHiddenYTranslationDescriptor, appBar.HiddenVerticalDelta() - height);
        auto area = absolute();
        auto offset = FlowDirection() == Xaml::FlowDirection::RightToLeft ? 0.f : area.Width - overflowSize.Width;
        offset = std::clamp(area.X + offset, 0.f, std::max(0.f, extent.Width - overflowSize.Width)) - area.X;
        set(data->OverflowContentHorizontalOffsetDescriptor, offset);
        data->update(data->OverflowContentClipRectDescriptor, Source::Inherited, box_value(Rect{ 0, 0, overflowSize.Width, height }));
    }

    bool CommandBar::uses_content_height() { return customHeight; }

    CommandBar::Size CommandBar::MeasureOverride(Size const& available)
    {
        auto insetSize = inset();
        lastWidth = available.Width - insetSize.Left - insetSize.Right;
        if (auto content = GetTemplateChild(L"ContentControl").try_as<Visual>())
        {
            content.Measure(available);
            lastWidth -= content.DesiredSize().Width;
        }
        refresh();
        auto result = AppBar::MeasureOverride(available);
        bool automatic = hasSecondary || (!hosted_in_flyout() && (hasBottomLabel || ClosedDisplayMode() != AppBarClosedDisplayMode::Compact ||
            (contentHeight - compactHeight) * RasterizationScale() >= .5));
        if (showMore != overflow_button(automatic))
        {
            refresh();
            result = AppBar::MeasureOverride(available);
        }
        set_overflow_metrics(available);
        return result;
    }

    CommandBar::Size CommandBar::ArrangeOverride(Size const& size)
    {
        auto result = AppBar::ArrangeOverride(size);
        if (IsOpen()) set_overflow_metrics(size);
        return result;
    }

    void CommandBar::update_state(bool transitions)
    {
        if (applied)
        {
            go_to_state(hasSecondary ? (hasPrimary ? L"BothCommands" : L"SecondaryCommandsOnly") : L"PrimaryCommandsOnly", transitions);
            go_to_state(IsDynamicOverflowEnabled() ? L"DynamicOverflowEnabled" : L"DynamicOverflowDisabled", transitions);
            if (!Template())
                if (auto view = primaryView.get())
                    view.Visibility((!hosted_in_flyout() || hasPrimary) && (IsOpen() || ClosedDisplayMode() == AppBarClosedDisplayMode::Compact) ?
                        Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        AppBar::update_state(transitions);
    }

    namespace
    {
        Visuals focus_targets(Controls::ItemsControl const& view, Primitives::ButtonBase const& more)
        {
            Visuals list;
            if (view)
                for (auto const& item : view.Items())
                {
                    auto value = item.try_as<Xaml::UIElement>();
                    if (!value || item.try_as<Controls::AppBarSeparator>() || value.Visibility() != Xaml::Visibility::Visible) continue;
                    if (auto control = value.try_as<Controls::Control>(); control && !control.IsEnabled() && !control.AllowFocusWhenDisabled()) continue;
                    if (item.try_as<Controls::AppBarElementContainer>())
                        if (auto content = Input::FocusManager::FindFirstFocusableElement(value).try_as<Xaml::UIElement>()) value = content;
                    list.push_back(value);
                }
            if (more && more.Visibility() == Xaml::Visibility::Visible && more.IsEnabled()) list.push_back(more);
            return list;
        }

        bool move_to(Xaml::UIElement const& target, Controls::ItemsControl const& view)
        {
            if (!target || !target.Focus(Xaml::FocusState::Keyboard)) return false;
            if (view)
            {
                auto impl = get_self<ItemsControl>(view);
                if (auto scroll = impl->GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>())
                {
                    auto top = target.TransformToVisual(scroll).TransformPoint({}).Y;
                    auto bottom = top + target.RenderSize().Height;
                    if (top < 0) scroll.ChangeView(nullptr, scroll.VerticalOffset() + top, nullptr, true);
                    else if (bottom > scroll.ViewportHeight())
                        scroll.ChangeView(nullptr, scroll.VerticalOffset() + bottom - scroll.ViewportHeight(), nullptr, true);
                }
            }
            return true;
        }
    }

    bool CommandBar::focus_command(bool overflow, bool last)
    {
        auto view = overflow ? secondaryView.get().try_as<Controls::ItemsControl>() : primaryView.get();
        auto list = focus_targets(view, overflow ? nullptr : more.get());
        if (last) std::reverse(list.begin(), list.end());
        for (auto const& item : list) if (move_to(item, view)) return true;
        return false;
    }

    bool CommandBar::navigate(Key key, bool overflow)
    {
        if (key == Key::Escape && IsOpen())
        {
            if (hosted_in_flyout() || !allow_collapse()) return false;
            IsOpen(false);
            return true;
        }
        bool up = key == Key::Up || key == Key::GamepadDPadUp;
        bool down = key == Key::Down || key == Key::GamepadDPadDown;
        bool flyout = hosted_in_flyout();
        if (flyout && (up || down))
        {
            // Vertical navigation visits both lists in logical order, including
            // the More button. Crossing into the overflow opens it on demand.
            auto strip = primaryView.get();
            auto menu = secondaryView.get().try_as<Controls::ItemsControl>();
            auto targets = focus_targets(strip, more.get());
            auto firstOverflow = targets.size();
            auto secondary = focus_targets(menu, nullptr);
            targets.insert(targets.end(), secondary.begin(), secondary.end());
            if (targets.empty() || !host()) return false;
            auto current = std::find(targets.begin(), targets.end(), host()->focused.get());
            if (current == targets.end()) return true;
            auto index = size_t(current - targets.begin());
            auto next = (index + (up ? targets.size() - 1 : 1)) % targets.size();
            if (next >= firstOverflow && !IsOpen()) IsOpen(true);
            if (next < firstOverflow || IsOpen()) move_to(targets[next], next < firstOverflow ? strip : menu);
            return true;
        }
        if (!overflow && (up || down || (key == Key::Tab && flyout)) && hasSecondary)
        {
            if (!IsOpen()) IsOpen(true);
            return IsOpen() && focus_command(true, up);
        }
        if (overflow && key == Key::Tab && flyout) return focus_command(false, false);
        if (key == Key::Home || key == Key::End) return focus_command(overflow, key == Key::End);
        bool left = key == Key::Left || key == Key::GamepadDPadLeft;
        bool right = key == Key::Right || key == Key::GamepadDPadRight;
        if (flyout && overflow && (left || right)) return true;
        if (overflow ? !(up || down) : !(left || right)) return false;
        bool reverse = overflow ? up : left != (FlowDirection() == Xaml::FlowDirection::RightToLeft);
        auto view = overflow ? secondaryView.get().try_as<Controls::ItemsControl>() : primaryView.get();
        auto list = focus_targets(view, overflow ? nullptr : more.get());
        if (list.empty() || !host()) return false;
        auto it = std::find(list.begin(), list.end(), host()->focused.get());
        if (it == list.end()) return focus_command(overflow, reverse);
        auto index = int(it - list.begin()) + (reverse ? -1 : 1);
        auto count = int(list.size());
        // In a flyout horizontal navigation stops at either end of the strip.
        if (flyout && (index < 0 || index == count)) return true;
        return move_to(list[(index + count) % count], view);
    }

    void CommandBar::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!args.Handled() && navigate(args.Key(), false)) args.Handled(true);
        if (!hosted_in_flyout()) AppBar::OnKeyDown(args);
    }

    void CommandBar::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        AppBar::OnProcessKeyboardAccelerators(args);
        if (args.Handled()) return;
        for (auto const& list : { PrimaryCommands(), SecondaryCommands() })
            for (auto const& item : snapshot(list))
            {
                if (!visible(item)) continue;
                auto target = item.as<Visual>();
                if (node(target).enabled()) target.TryInvokeKeyboardAccelerator(args);
                if (args.Handled()) return;
            }
    }

    Object CommandBarOverflowPresenter::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return ItemsControl::initial(key);
    }

    Xaml::UIElement CommandBarOverflowPresenter::default_content()
    {
        Media::Brush brush{ nullptr };
        if (auto value = resource(L"CommandBarOverflowPresenterBackground")) brush = value->try_as<Media::Brush>();
        if (!brush)
        {
            using Color = winrt::Windows::UI::Color;
            brush = Media::SolidColorBrush(ActualTheme() == Xaml::ElementTheme::Dark ?
                Color{ 255, 32, 32, 32 } : Color{ 255, 255, 255, 255 });
        }
        update(BackgroundDescriptor, Source::Inherited, brush);
        Controls::ScrollViewer scroll;
        scroll.Name(L"ScrollViewer");
        scroll.IsTabStop(false);
        scroll.HorizontalScrollMode(Controls::ScrollMode::Disabled);
        scroll.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Auto);
        scroll.Content(ItemsControl::default_content());
        scroll.ApplyTemplate();
        get_self<Xaml::implementation::FrameworkElement>(scroll.as<Element>())->scopeRoot = true;
        return scroll;
    }

    void CommandBarOverflowPresenter::display_mode(bool full, bool up)
    {
        if (fullWidth == full && openUp == up) return;
        fullWidth = full;
        openUp = up;
        update_state(false);
    }

    void CommandBarOverflowPresenter::update_state(bool transitions)
    {
        go_to_state(!fullWidth ? L"DisplayModeDefault" : openUp ? L"FullWidthOpenUp" : L"FullWidthOpenDown", transitions);
    }

    void CommandBarOverflowPresenter::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto owner = bar.get(); owner && !args.Handled() && get_self<CommandBar>(owner)->navigate(args.Key(), true))
            args.Handled(true);
    }
}

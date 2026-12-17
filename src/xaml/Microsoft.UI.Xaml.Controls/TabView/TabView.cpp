// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_TABLAYOUT)
    TabView::Visual TabView::default_content()
    {
        using Grid = Controls::Grid;
        using Presenter = Controls::ContentPresenter;
        Grid root;
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            root.RowDefinitions().Append(row);
        }
        Grid bar;
        bar.Name(L"TabContainerGrid");
        template_binding(bar, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        root.Children().Append(bar);
        for (int i = 0; i < 6; ++i)
        {
            Controls::ColumnDefinition definition;
            definition.Width({ 1, i == 5 ? GridUnitType::Star : GridUnitType::Auto });
            bar.ColumnDefinitions().Append(definition);
        }
        auto present = [&](wchar_t const* name, int32_t index, Identifier const& data, Identifier const& blueprint)
        {
            Presenter presenter;
            presenter.Name(name);
            template_binding(presenter, Presenter::ContentProperty(), data);
            template_binding(presenter, Presenter::ContentTemplateProperty(), blueprint);
            Grid::SetColumn(presenter, index);
            bar.Children().Append(presenter);
        };
        present(L"LeftContentPresenter", 0, TabStripHeaderProperty(), TabStripHeaderTemplateProperty());
        present(L"RightContentPresenter", 5, TabStripFooterProperty(), TabStripFooterTemplateProperty());
        auto scroll = [&](bool next)
        {
            Primitives::RepeatButton button;
            button.Name(next ? L"ScrollIncreaseButton" : L"ScrollDecreaseButton");
            button.Content(box_value(hstring(next ? L"\u203A" : L"\u2039")));
            button.Width(28);
            button.IsTabStop(false);
            button.Visibility(Xaml::Visibility::Collapsed);
            Grid::SetColumn(button, next ? 3 : 1);
            bar.Children().Append(button);
        };
        scroll(false);
        scroll(true);
        Primitives::TabViewListView list;
        list.Name(L"TabListView");
        list.MinHeight(36);
        template_binding(list, PaddingProperty(), PaddingProperty());
        Grid::SetColumn(list, 2);
        bar.Children().Append(list);
        Controls::Button button;
        button.Name(L"AddButton");
        button.Content(box_value(L"+"));
        button.Width(32);
        button.Height(28);
        button.VerticalAlignment(Xaml::VerticalAlignment::Center);
        Grid::SetColumn(button, 4);
        bar.Children().Append(button);
        Presenter content;
        content.Name(L"TabContentPresenter");
        template_binding(content, Presenter::BorderBrushProperty(), BorderBrushProperty());
        template_binding(content, Presenter::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(content, Presenter::CornerRadiusProperty(), CornerRadiusProperty());
        Grid::SetRow(content, 1);
        root.Children().Append(content);
        return root;
    }

    void TabView::connect_scroll()
    {
        auto view = strip.get();
        if (!view) return;
        auto scroll = get_self<ListViewBase>(view.as<Controls::ListViewBase>())->scroll_host();
        if (!scroll || scroll == scroller.get()) return;
        scroller = scroll;
        if (!Template()) scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Hidden);
        auto token = scroll.ViewChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->update_scroll();
        });
        detach.emplace_back([weak = scroller, token] { if (auto scroll = weak.get()) scroll.ViewChanged(token); });
        auto attach = [&](bool next)
        {
            hstring name = next ? L"ScrollIncreaseButton" : L"ScrollDecreaseButton";
            auto button = GetTemplateChild(name).try_as<Primitives::RepeatButton>();
            if (!button) button = scroll.FindName(name).try_as<Primitives::RepeatButton>();
            if (!button) return;
            (next ? increase : decrease) = button;
            auto label = next ? bar_resource(L"TabViewScrollIncreaseButtonTooltip", L"Scroll tab list forward") :
                bar_resource(L"TabViewScrollDecreaseButtonTooltip", L"Scroll tab list backward");
            if (Automation::AutomationProperties::GetName(button).empty())
                Automation::AutomationProperties::SetName(button, label);
            if (!Controls::ToolTipService::GetToolTip(button))
                Controls::ToolTipService::SetToolTip(button, box_value(label));
            auto click = button.Click([weak = scroller, next](auto const&, auto const&)
            {
                if (auto scroll = weak.get())
                    scroll.ScrollToHorizontalOffset(std::clamp(scroll.HorizontalOffset() + (next ? 50 : -50), 0.0,
                        std::max(0.0, scroll.ScrollableWidth())));
            });
            detach.emplace_back([weak = make_weak(button), click] { if (auto button = weak.get()) button.Click(click); });
        };
        attach(false);
        attach(true);
        update_scroll();
    }

    void TabView::update_scroll()
    {
        if (auto scroll = scroller.get())
        {
            auto start = decrease.get(), end = increase.get();
            auto visible = scroll.ScrollableWidth() > .1 ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
            if (start)
            {
                start.Visibility(visible);
                start.IsEnabled(scroll.HorizontalOffset() > .1);
            }
            if (end)
            {
                end.Visibility(visible);
                end.IsEnabled(scroll.HorizontalOffset() + .1 < scroll.ScrollableWidth());
            }
        }
    }

    TabView::Size TabView::MeasureOverride(Size const& size)
    {
        if (available != size.Width) delayResize = false;
        available = size.Width;
        update_widths();
        auto desired = Control::MeasureOverride(size);
        update_widths();
        return desired;
    }

    TabView::Size TabView::ArrangeOverride(Size const& size)
    {
        auto result = Control::ArrangeOverride(size);
        connect_scroll();
        update_scroll();
        if (CanTearOutTabs() && IsLoaded() && phase == Move::Idle) update_region();
        return result;
    }

    void TabView::tab_prepared(Tab const& tab)
    {
        auto row = get_self<TabViewItem>(tab);
        row->view = self().as<View>();
        row->update_width(tabWidth);
        row->update_state(false);
        if (tab == selected_tab()) update_content();
    }

    void TabView::update_widths()
    {
        auto view = strip.get();
        if (!view || resizing || phase != Move::Idle) return;
        resizing = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ resizing };
        auto count = int32_t(view.Items().Size());
        auto slots = count + int32_t(dragOver);
        auto theme = [&](wchar_t const* key, double fallback)
        {
            auto value = resource(key);
            return value ? unbox_value_or<double>(*value, fallback) : fallback;
        };
        auto minimum = theme(L"TabViewItemMinWidth", 48.0);
        auto maximum = std::max(minimum, theme(L"TabViewItemMaxWidth", 200.0));
        auto padding = Padding();
        auto space = available > 0 ? available : std::numeric_limits<double>::infinity();
        if (auto left = header.get()) space -= left.DesiredSize().Width;
        if (auto right = footer.get()) space -= right.DesiredSize().Width;
        if (auto button = add.get(); button && IsAddTabButtonVisible())
            space -= std::max(32.f, button.DesiredSize().Width);
        if (!Template() && space < minimum * slots + padding.Left + padding.Right) space -= 56;
        space = std::max(0.0, space);
        if (auto definition = column.get()) definition.MaxWidth(space);
        auto list = get_self<ListViewBase>(view.as<Controls::ListViewBase>());
        list->update(MaxWidthDescriptor, Source::Template, box_value(space));
        if (TabWidthMode() != TabViewWidthMode::Equal || !slots) tabWidth = 0;
        else if (!delayResize || !tabWidth)
            tabWidth = std::clamp((space - padding.Left - padding.Right) / slots, minimum, maximum);
        for (int32_t i = 0; i < count; ++i)
            if (auto tab = tab_at(i)) get_self<TabViewItem>(tab)->update_width(tabWidth);
        // Reserving the drop slot must preserve any local width on a custom strip.
        if (dragOver)
            list->update(MinWidthDescriptor, Source::Coercion, box_value(std::min(space, (tabWidth > 0 ? tabWidth : minimum) * slots)));
        else list->update(MinWidthDescriptor, Source::Coercion, std::nullopt);
    }

    void TabView::update_states()
    {
        auto view = strip.get();
        if (!view) return;
        auto index = SelectedIndex();
        bool active = !!dragging.get() || view.IsDragSource();
        if (Template())
        {
            using States = Xaml::VisualStateManager;
            States::GoToState(self().as<Controls::Control>(), active ? L"SingleBottomBorderLine" : L"NormalBottomBorderLine", false);
            States::GoToState(view, active ? L"NoBottomBorderLine" : L"NormalBottomBorderLine", false);
            if (auto scroll = scroller.get()) States::GoToState(scroll, active ? L"NoBottomBorderLine" : L"NormalBottomBorderLine", false);
        }
        for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
        {
            auto row = tab_at(i);
            if (!row) continue;
            auto next = tab_at(i + 1);
            auto state = active || i == index ? L"NoBottomBorderLine" : i == index - 1 ? L"LeftOfSelectedTab" :
                index >= 0 && i == index + 1 ? L"RightOfSelectedTab" : L"NormalBottomBorderLine";
            bool show = i != index && i + 1 != index && (!next || !get_self<TabViewItem>(next)->pointer_over());
            get_self<TabViewItem>(row)->adjacent(state, show, row == dragging.get());
        }
    }
#elif defined(WINUI_XAML_FROM_TABTEAROUT)
    UI::WindowId TabView::window_id()
    {
        if (auto root = XamlRoot())
            if (auto environment = root.ContentIslandEnvironment()) return environment.AppWindowId();
        return {};
    }

    TabView::Rect TabView::bounds(Element const& element)
    {
        return element.TransformToVisual(nullptr).TransformBounds(
            { 0, 0, float(element.ActualWidth()), float(element.ActualHeight()) });
    }

    void TabView::detach_window()
    {
        if (auto source = std::exchange(pointerSource, nullptr))
        {
            source.EnteringMoveSize(enterToken);
            source.EnteredMoveSize(enteredToken);
            source.WindowRectChanging(moveToken);
            source.ExitedMoveSize(exitToken);
            registered = {};
            if (auto old = std::exchange(caption, std::nullopt)) caption_region(source, old, std::nullopt);
        }
    }

    void TabView::watch_window(bool enable)
    {
        auto id = enable ? window_id() : UI::WindowId{};
        auto instance = self().as<View>();
        std::erase_if(targets, [&](auto const& entry)
        {
            auto target = entry.get();
            return !target || target == instance;
        });
        if (id.Value != registered.Value || !enable) detach_window();
        if (!enable || !id.Value) return;
        targets.emplace_back(instance);
        if (!pointerSource)
        {
            pointerSource = PointerSource::GetForWindowId(id);
            if (!pointerSource) return;
            registered = id;
            enterToken = pointerSource.EnteringMoveSize([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->entering(args);
            });
            enteredToken = pointerSource.EnteredMoveSize([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && owner->phase == Move::Starting)
                    owner->phase = owner->TabItems().Size() > 1 ? Move::Within : Move::TornOut;
            });
            moveToken = pointerSource.WindowRectChanging([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->moving(args);
            });
            exitToken = pointerSource.ExitedMoveSize([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->exited();
            });
        }
        update_region();
    }

    void TabView::update_region()
    {
        if (!IsLoaded() || !CanTearOutTabs()) return;
        if (window_id().Value != registered.Value) { watch_window(true); return; }
        auto view = strip.get();
        if (!pointerSource || !view || !view.IsLoaded()) return;
        auto converter = XamlRoot().CoordinateConverter();
        if (!converter) return;
        auto rect = bounds(view);
        if (rect.X < 0 || rect.Y < 0) return;
        auto window = UI::Content::ContentCoordinateConverter::CreateForWindowId(registered);
        auto local = window.ConvertScreenToLocal(converter.ConvertLocalToScreen(rect));
        ScreenRect area{ int32_t(local.X), int32_t(local.Y), int32_t(local.Width), int32_t(local.Height) };
        if (caption && *caption == area) return;
        caption_region(pointerSource, caption, area);
        caption = area;
    }

    TabView::Tab TabView::hit_tab(Point const& point)
    {
        auto view = strip.get();
        if (!view || !contains(bounds(view), point)) return nullptr;
        for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
            if (auto tab = tab_at(i); tab && enabled_at(i) && contains(bounds(tab), point)) return tab;
        return nullptr;
    }

    void TabView::entering(UI::Input::EnteringMoveSizeEventArgs const& args)
    {
        if (args.MoveSizeOperation() != UI::Input::MoveSizeOperation::Move || phase != Move::Idle) return;
        auto root = XamlRoot();
        if (!root || !root.CoordinateConverter()) return;
        auto tab = hit_tab(root.CoordinateConverter().ConvertScreenToLocal(args.PointerScreenPoint()));
        if (!tab) return;
        auto item = strip.get().ItemFromContainer(tab);
        auto location = bounds(tab);
        origin = { location.X, location.Y };
        offset = {};
        SelectedItem(item);
        auto id = registered;
        if (TabItems().Size() > 1)
        {
            auto request = make_self<TabViewTabTearOutWindowRequestedEventArgs>(item, tab);
            notify(L"Microsoft.UI.Xaml.Controls.TabView.TabTearOutWindowRequested",
                request.as<Controls::TabViewTabTearOutWindowRequestedEventArgs>());
            id = request->NewWindowId();
            if (!id.Value || id.Value == registered.Value) return;
            auto next = UI::GetWindowFromWindowId(id);
            auto current = UI::GetWindowFromWindowId(registered);
            WINDOWPLACEMENT placement{};
            placement.length = sizeof(placement);
            RECT rect{};
            if (!next || !current || !GetWindowPlacement(current, &placement) || !GetWindowRect(current, &rect)) return;
            args.MoveSizeWindowId(id);
            auto normal = placement.rcNormalPosition;
            SetWindowPos(next, current, rect.left, rect.top, normal.right - normal.left, normal.bottom - normal.top,
                SWP_SHOWWINDOW | SWP_NOACTIVATE);
            // The move loop requires a visible target when it starts.
            if (auto queue = DispatcherQueue())
                queue.TryEnqueue([weak = get_weak(), id]
                {
                    if (auto owner = weak.get(); owner && owner->movingWindow.Value == id.Value &&
                        (owner->phase == Move::Within || owner->phase == Move::Starting))
                        if (auto window = Window::GetFromWindowId(id)) window.Hide();
                });
        }
        movingWindow = id;
        movingTab.set(tab);
        movingItem.set(item);
        containing = self().as<View>();
        phase = Move::Starting;
    }

    void TabView::moving(UI::Input::WindowRectChangingEventArgs const& args)
    {
        if (phase == Move::Within)
        {
            auto view = containing.get();
            if (!view || !view.XamlRoot()) return;
            auto owner = get_self<TabView>(view);
            auto strip = owner->strip.get();
            auto current = owner->tab_for(movingItem.get());
            if (!current || !strip) return;
            auto point = view.XamlRoot().CoordinateConverter().ConvertScreenToLocal(args.PointerScreenPoint());
            if (contains(bounds(strip), point, 1))
            {
                if (auto tab = owner->hit_tab(point); tab && tab != current)
                    owner->move_to(current, strip.IndexFromContainer(tab));
            }
            else tear_out(current);
        }
        else if (phase == Move::TornOut) merge(args.PointerScreenPoint());
        else return;
        if (auto root = XamlRoot())
        {
            auto rect = args.NewWindowRect();
            rect.X -= int32_t(offset.X * root.RasterizationScale());
            rect.Y -= int32_t(offset.Y * root.RasterizationScale());
            args.NewWindowRect(rect);
        }
    }

    void TabView::tear_out(Tab const& tab)
    {
        auto view = containing.get();
        if (!view) return;
        auto item = movingItem.get();
        get_self<TabView>(view)->notify(L"Microsoft.UI.Xaml.Controls.TabView.TabTearOutRequested",
            make_self<TabViewTabTearOutRequestedEventArgs>(item, tab, movingWindow)
                .as<Controls::TabViewTabTearOutRequestedEventArgs>());
        phase = Move::TornOut;
        containing = nullptr;
        if (auto window = Window::GetFromWindowId(movingWindow)) window.Show();
        auto candidates = targets;
        for (auto const& entry : candidates)
        {
            auto target = entry.get();
            if (!target || get_self<TabView>(target)->window_id().Value != movingWindow.Value) continue;
            uint32_t index{};
            if (!target.TabItems().IndexOf(item, index)) continue;
            containing = target;
            target.UpdateLayout();
            if (auto row = target.ContainerFromIndex(int32_t(index)).try_as<Tab>())
            {
                auto position = bounds(row);
                offset = { position.X - origin.X, position.Y - origin.Y };
            }
            break;
        }
    }

    int32_t TabView::insertion(ScreenPoint const& screen)
    {
        auto root = XamlRoot();
        auto list = strip.get();
        if (!root || !list || !root.CoordinateConverter()) return -1;
        auto point = root.CoordinateConverter().ConvertScreenToLocal(screen);
        auto button = add.get();
        if (!contains(bounds(list), point) && !(button && IsAddTabButtonVisible() && contains(bounds(button), point))) return -1;
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        int32_t count = int32_t(list.Items().Size());
        for (int32_t index = 0; index < count; ++index)
        {
            auto row = tab_at(index);
            if (!row) continue;
            auto rect = bounds(row);
            if ((point.X < rect.X + rect.Width / 2) != rtl) return index;
        }
        return count;
    }

    void TabView::merge(ScreenPoint const& screen)
    {
        auto tab = movingTab.get();
        auto item = movingItem.get();
        auto candidates = targets;
        for (auto const& entry : candidates)
        {
            auto target = entry.get();
            if (!target || target == containing.get() || !target.IsLoaded() || !target.CanTearOutTabs()) continue;
            auto other = get_self<TabView>(target);
            if (other->window_id().Value == movingWindow.Value) continue;
            auto index = other->insertion(screen);
            if (index < 0) continue;
            auto args = make_self<TabViewExternalTornOutTabsDroppingEventArgs>(item, tab, index);
            other->notify(L"Microsoft.UI.Xaml.Controls.TabView.ExternalTornOutTabsDropping",
                args.as<Controls::TabViewExternalTornOutTabsDroppingEventArgs>());
            if (!args->AllowDrop()) continue;
            other->notify(L"Microsoft.UI.Xaml.Controls.TabView.ExternalTornOutTabsDropped",
                make_self<TabViewExternalTornOutTabsDroppedEventArgs>(item, tab, index)
                    .as<Controls::TabViewExternalTornOutTabsDroppedEventArgs>());
            target.SelectedItem(item);
            if (auto next = Window::GetFromWindowId(other->window_id())) next.MoveInZOrderAtTop();
            containing = target;
            phase = Move::Within;
            offset = {};
            if (auto window = Window::GetFromWindowId(movingWindow)) window.Hide();
            break;
        }
    }

    void TabView::exited()
    {
        if (phase == Move::Idle) return;
        auto id = movingWindow;
        auto current = containing.get();
        phase = Move::Idle;
        movingWindow = {};
        movingItem.set(nullptr);
        movingTab.set(nullptr);
        containing = nullptr;
        if (auto window = Window::GetFromWindowId(id); window && !window.IsVisible())
        {
            std::erase_if(targets, [&](auto const& weak)
            {
                auto view = weak.get();
                return !view || get_self<TabView>(view)->window_id().Value == id.Value;
            });
            if (auto hwnd = UI::GetWindowFromWindowId(id)) PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
        else if (current) get_self<TabView>(current)->update_region();
        update_region();
        update_widths();
    }
#else
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/TabViewListView/TabViewListView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewTabCloseRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewTabDragStartingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewTabDragCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewTabDroppedOutsideEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/SelectionChangedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using PrimitiveStrip = Primitives::TabViewListView;
        using StripImpl = Primitives::implementation::TabViewListView;
        using Action = winrt::Windows::Foundation::Collections::CollectionChange;
        using Key = mux::runtime::Key;
        using Modifiers = winrt::Windows::System::VirtualKeyModifiers;
        struct Updating
        {
            bool& flag;
            bool previous;
            explicit Updating(bool& value) : flag(value), previous(std::exchange(value, true)) {}
            ~Updating() { flag = previous; }
        };

        bool inside(Xaml::UIElement const& root)
        {
            if (!root || !root.XamlRoot()) return false;
            auto focused = Input::FocusManager::GetFocusedElement(root.XamlRoot()).try_as<Xaml::UIElement>();
            for (; focused; focused = Xaml::implementation::UIElement::node(focused).visual_parent())
                if (focused == root) return true;
            return false;
        }
    }

    TabView::TabView()
    {
        initialize(TabItemsDescriptor, make_self<ItemCollection>().as<Vector>());
        initialize(IsTabStopDescriptor, box_value(false));
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->watch_window(view->CanTearOutTabs());
        });
        Unloaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->watch_window(false);
        });
    }

    TabView::~TabView()
    {
        disconnect();
        try { detach_window(); }
        catch (hresult_error const&) { /* The app window may already have closed. */ }
    }

    TabView::Peer TabView::OnCreateAutomationPeer()
    {
        return Automation::Peers::TabViewAutomationPeer(self().as<View>());
    }

    TabView::Container TabView::ContainerFromIndex(int32_t index)
    {
        auto view = strip.get();
        return view ? view.ContainerFromIndex(index) : nullptr;
    }

    TabView::Container TabView::ContainerFromItem(Object const& item)
    {
        auto view = strip.get();
        return view ? view.ContainerFromItem(item) : nullptr;
    }

    TabView::Tab TabView::tab_at(int32_t index)
    {
        return ContainerFromIndex(index).try_as<Tab>();
    }

    TabView::Tab TabView::tab_for(Object const& item)
    {
        if (auto tab = item.try_as<Tab>()) return tab;
        return ContainerFromItem(item).try_as<Tab>();
    }

    TabView::Tab TabView::selected_tab()
    {
        auto selected = SelectedItem();
        if (auto tab = tab_at(SelectedIndex())) return tab;
        return tab_for(selected);
    }

    void TabView::disconnect()
    {
        for (auto& revoke : detach) revoke();
        detach.clear();
        if (auto previous = strip.get())
        {
            if (auto old = previous.try_as<PrimitiveStrip>()) get_self<StripImpl>(old)->view = nullptr;
            node(previous).update(MaxWidthDescriptor, Source::Template, std::nullopt);
            if (dragOver) node(previous).update(MinWidthDescriptor, Source::Coercion, std::nullopt);
        }
        dragOver = false;
        strip = nullptr;
        scroller = nullptr;
        increase = nullptr;
        decrease = nullptr;
    }

    void TabView::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnApplyTemplate");
        Control::OnApplyTemplate();
        disconnect();
        auto view = GetTemplateChild(L"TabListView").try_as<Strip>();
        strip = view;
        body = GetTemplateChild(L"TabContentPresenter").try_as<Controls::ContentPresenter>();
        header = GetTemplateChild(L"LeftContentPresenter").try_as<Controls::ContentPresenter>();
        footer = GetTemplateChild(L"RightContentPresenter").try_as<Controls::ContentPresenter>();
        column = GetTemplateChild(L"TabColumn").try_as<Controls::ColumnDefinition>();
        add = GetTemplateChild(L"AddButton").try_as<Controls::Button>();
        if (!acceleratorSet)
        {
            auto bind = [&](Key key, bool shift)
            {
                Input::KeyboardAccelerator accelerator;
                accelerator.Key(key);
                accelerator.Modifiers(shift ? Modifiers::Control | Modifiers::Shift : Modifiers::Control);
                accelerator.ScopeOwner(self());
                accelerator.Invoked([weak = get_weak(), key, shift](auto const&, auto const& args)
                {
                    if (auto owner = weak.get()) args.Handled(owner->shortcut(key, shift));
                });
                KeyboardAccelerators().Append(accelerator);
            };
            bind(Key::F4, false);
            bind(Key::Tab, false);
            bind(Key::Tab, true);
            acceleratorSet = true;
        }
        if (auto button = add.get())
        {
            using AP = Automation::AutomationProperties;
            if (AP::GetName(button).empty()) AP::SetName(button, bar_resource(L"TabViewAddButtonName", L"Add New Tab"));
            if (!Controls::ToolTipService::GetToolTip(button)) Controls::ToolTipService::SetToolTip(button, box_value(bar_resource(L"TabViewAddButtonTooltip", L"Add new tab")));
            auto token = button.Click([weak = get_weak()](auto const&, Xaml::RoutedEventArgs const& args)
            {
                if (auto owner = weak.get())
                {
                    owner->notify<Object>(L"Microsoft.UI.Xaml.Controls.TabView.AddTabButtonClick", args);
                    if (auto automation = owner->peer.get())
                        automation.RaiseNotificationEvent(Automation::Peers::AutomationNotificationKind::ItemAdded,
                            Automation::Peers::AutomationNotificationProcessing::MostRecent,
                            bar_resource(L"TabViewNewTabAddedNotification", L"New tab added."),
                            L"TabViewNewTabAddedNotificationActivityId");
                }
            });
            detach.emplace_back([weak = add, token] { if (auto button = weak.get()) button.Click(token); });
        }
        if (auto grid = GetTemplateChild(L"TabContainerGrid").try_as<Visual>())
        {
            auto enter = grid.PointerEntered([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->pointerInside = true;
            });
            auto exit = grid.PointerExited([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                {
                    owner->pointerInside = owner->delayResize = false;
                    owner->update_widths();
                }
            });
            detach.emplace_back([weak = make_weak(grid), enter, exit]
            {
                if (auto grid = weak.get()) { grid.PointerEntered(enter); grid.PointerExited(exit); }
            });
        }
        if (!view) return;
        if (auto tabs = view.try_as<PrimitiveStrip>()) get_self<StripImpl>(tabs)->view = self().as<View>();
        {
            Updating guard(preparing);
            auto previous = TabItems();
            configure();
            if (!TabItemsSource() && previous != view.Items())
                view.Items().ReplaceAll(mux::runtime::item_snapshot(previous));
            update(TabItemsDescriptor, Source::Inherited, view.Items());
            connect_strip(view);
            view.ApplyTemplate();
            connect_scroll();
        }
        select();
        update_content();
        update_widths();
        if (CanTearOutTabs() && IsLoaded()) watch_window(true);
    }

    void TabView::connect_strip(Strip const& view)
    {
        auto itemToken = view.Items().VectorChanged([weak = get_weak()](auto const&, Change const& args)
        {
            if (auto owner = weak.get()) owner->items_changed(args);
        });
        auto selection = view.SelectionChanged([weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->selection_changed(args);
        });
        auto start = view.DragItemsStarting([weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->drag_start(args);
        });
        auto end = view.DragItemsCompleted([weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->drag_completed(args);
        });
        auto focus = view.GettingFocus([weak = strip](auto const&, Input::GettingFocusEventArgs const& args)
        {
            // Overlapping separators can make the adjacent tab a vertical focus candidate.
            auto direction = args.Direction();
            if (direction != Input::FocusNavigationDirection::Up && direction != Input::FocusNavigationDirection::Down) return;
            auto list = weak.get();
            auto from = args.OldFocusedElement().try_as<Tab>();
            auto to = args.NewFocusedElement().try_as<Tab>();
            if (!list || !from || !to || list.IndexFromContainer(from) < 0 || list.IndexFromContainer(to) < 0) return;
            if (args.InputDevice() == Input::FocusInputDeviceKind::GameController && list.XamlRoot())
            {
                Input::FindNextElementOptions options;
                options.ExclusionRect(bounds(list));
                options.SearchRoot(list.XamlRoot().Content());
                auto next = Input::FocusManager::FindNextElement(direction, options);
                if (!next || !args.TrySetNewFocusedElement(next)) args.Cancel(true);
            }
            else args.Cancel(true);
            args.Handled(true);
        });
        detach.emplace_back([weak = strip, itemToken, selection, start, end, focus]
        {
            if (auto view = weak.get())
            {
                view.Items().VectorChanged(itemToken);
                view.SelectionChanged(selection);
                view.DragItemsStarting(start);
                view.DragItemsCompleted(end);
                view.GettingFocus(focus);
            }
        });
        if (!view.try_as<PrimitiveStrip>())
        {
            auto over = view.DragOver([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->drag_over(args);
            });
            auto dropped = view.Drop([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->drop(args);
            });
            detach.emplace_back([weak = strip, over, dropped]
            {
                if (auto view = weak.get()) { view.DragOver(over); view.Drop(dropped); }
            });
        }
    }

    void TabView::configure()
    {
        if (auto button = add.get())
        {
            button.Visibility(IsAddTabButtonVisible() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            button.Command(AddTabButtonCommand());
            button.CommandParameter(AddTabButtonCommandParameter());
        }
        auto view = strip.get();
        if (!view) return;
        view.SelectionMode(ListViewSelectionMode::Single);
        view.CanDragItems(CanDragTabs());
        view.CanReorderItems(CanReorderTabs());
        view.AllowDrop(AllowDropTabs());
        view.ItemTemplate(TabItemTemplate());
        view.ItemTemplateSelector(TabItemTemplateSelector());
        if (TabItemsSource() && CanReorderTabs() && AllowDropTabs())
        {
            // Copy the shared transition collection before removing transitions
            // that can retain an old parent while a bound tab is being moved.
            if (auto current = view.ItemContainerTransitions())
            {
                Media::Animation::TransitionCollection filtered;
                for (auto const& transition : current)
                    if (!transition.try_as<Media::Animation::AddDeleteThemeTransition>() &&
                        !transition.try_as<Media::Animation::ContentThemeTransition>()) filtered.Append(transition);
                if (filtered.Size() != current.Size()) view.ItemContainerTransitions(filtered);
            }
        }
        if (view.ItemsSource() != TabItemsSource()) view.ItemsSource(TabItemsSource());
    }

    void TabView::replaced(Property const& key, Object const& old, Object const& value)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnPropertyChanged", true, key.name);
        Control::replaced(key, old, value);
        if (&key == &TemplateDescriptor) disconnect();
        else if (&key == &SelectedIndexDescriptor || &key == &SelectedItemDescriptor)
        {
            if (!changing)
                if (auto view = strip.get())
                {
                    if (&key == &SelectedItemDescriptor) view.SelectedItem(value);
                    else if (SelectedIndex() < int32_t(view.Items().Size())) view.SelectedIndex(SelectedIndex());
                    update_states();
                }
        }
        else if (&key == &CanTearOutTabsDescriptor) watch_window(CanTearOutTabs() && IsLoaded());
        else if (&key == &TabWidthModeDescriptor || &key == &CloseButtonOverlayModeDescriptor)
        {
            delayResize = false;
            update_widths();
            update_states();
        }
        else if (&key == &AddTabButtonCommandDescriptor || &key == &AddTabButtonCommandParameterDescriptor ||
            &key == &IsAddTabButtonVisibleDescriptor || &key == &CanDragTabsDescriptor || &key == &CanReorderTabsDescriptor ||
            &key == &AllowDropTabsDescriptor || &key == &TabItemTemplateDescriptor ||
            &key == &TabItemTemplateSelectorDescriptor || &key == &TabItemsSourceDescriptor)
        {
            configure();
            if (&key == &TabItemsSourceDescriptor) select();
            update_widths();
        }
    }

    void TabView::select()
    {
        if (auto view = strip.get())
        {
            if (ReadLocalValue(SelectedItemProperty()) != mux::runtime::unset_value() && SelectedItem())
                view.SelectedItem(SelectedItem());
            else if (SelectedIndex() < int32_t(view.Items().Size())) view.SelectedIndex(SelectedIndex());
            if (view.SelectedIndex() < 0 && view.Items().Size() && SelectedIndex() >= 0)
                view.SelectedIndex(0);
        }
    }

    bool TabView::enabled_at(int32_t i)
    {
        auto row = tab_at(i);
        if (!row && i >= 0 && uint32_t(i) < TabItems().Size()) row = TabItems().GetAt(i).try_as<Tab>();
        return !row || (row.IsEnabled() && row.Visibility() == Xaml::Visibility::Visible);
    }

    void TabView::items_changed(Change const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnItemsChanged");
        if (preparing) return;
        notify(L"Microsoft.UI.Xaml.Controls.TabView.TabItemsChanged", args);
        auto view = strip.get();
        if (!view) return;
        auto count = int32_t(view.Items().Size());
        bool removed = args.CollectionChange() == Action::ItemRemoved;
        delayResize = removed && pointerInside && args.Index() < uint32_t(count);
        if (view.SelectedIndex() >= 0)
        {
            Updating guard(changing);
            SelectedIndex(view.SelectedIndex());
            SelectedItem(view.SelectedItem());
        }
        else if (count && (removed || SelectedIndex() >= 0 || args.CollectionChange() == Action::Reset))
        {
            int32_t start = std::clamp(removed ? int32_t(args.Index()) : SelectedIndex(), 0, count - 1);
            for (int32_t i = 0; i < count; ++i)
            {
                auto index = (start + i) % count;
                if (enabled_at(index)) { view.SelectedIndex(index); break; }
            }
        }
        update_content();
        update_widths();
        update_states();
    }

    void TabView::selection_changed(Controls::SelectionChangedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnSelectionChanged");
        auto view = strip.get();
        if (!view || preparing) return;
        {
            Updating guard(changing);
            SelectedIndex(view.SelectedIndex());
            SelectedItem(view.SelectedItem());
        }
        update_content();
        update_states();
        if (SelectedItem()) view.ScrollIntoView(SelectedItem());
        raise<Controls::SelectionChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.TabView.SelectionChanged", self(), args);
    }

    void TabView::update_content()
    {
        auto presenter = body.get();
        if (!presenter || preparing) return;
        auto tab = selected_tab();
        bool move = inside(presenter);
        auto value = tab ? tab.Content() : nullptr;
        auto blueprint = tab ? tab.ContentTemplate() : nullptr;
        auto selector = tab ? tab.ContentTemplateSelector() : nullptr;
        if (presenter.Content() == value && presenter.ContentTemplate() == blueprint &&
            presenter.ContentTemplateSelector() == selector) return;
        presenter.Content(nullptr);
        presenter.ContentTemplate(blueprint);
        presenter.ContentTemplateSelector(selector);
        presenter.Content(value);
        if (move && tab)
        {
            auto target = Input::FocusManager::FindFirstFocusableElement(presenter).try_as<Visual>();
            if (!target || !target.Focus(Xaml::FocusState::Programmatic)) tab.Focus(Xaml::FocusState::Programmatic);
        }
    }

    void TabView::close(Tab const& tab, bool pointer)
    {
        auto view = strip.get();
        if (!view || !tab || !tab.IsClosable() || view.IndexFromContainer(tab) < 0) return;
        bool focused = inside(tab);
        auto args = make_self<TabViewTabCloseRequestedEventArgs>(view.ItemFromContainer(tab), tab)
            .as<Controls::TabViewTabCloseRequestedEventArgs>();
        delayResize = pointer && pointerInside;
        notify(L"Microsoft.UI.Xaml.Controls.TabView.TabCloseRequested", args);
        get_self<TabViewItem>(tab)->raise_close(args);
        if (focused && view.IndexFromContainer(tab) < 0)
        {
            if (auto next = selected_tab()) next.Focus(Xaml::FocusState::Keyboard);
            else if (auto button = add.get()) button.Focus(Xaml::FocusState::Keyboard);
        }
        update_widths();
    }

    bool TabView::shortcut(Key key, bool reverse)
    {
        if (key == Key::F4)
        {
            auto tab = selected_tab();
            if (!tab || !tab.IsClosable()) return false;
            close(tab, false);
            return true;
        }
        if (key != Key::Tab) return false;
        int32_t count = int32_t(TabItems().Size());
        for (int32_t step = 1; step <= count; ++step)
        {
            auto index = (SelectedIndex() + (reverse ? -step : step) + 2 * count) % count;
            if (!enabled_at(index)) continue;
            SelectedIndex(index);
            return true;
        }
        return false;
    }

    void TabView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnKeyDown");
        if (args.Handled()) return;
        auto key = args.Key();
        if ((GetKeyState(VK_CONTROL) & 0x8000) && !(GetKeyState(VK_MENU) & 0x8000))
            args.Handled(shortcut(key, (GetKeyState(VK_SHIFT) & 0x8000) != 0));
        else if (args.OriginalSource() == add.get() && (key == Key::Left || key == Key::Right))
            args.Handled(move_focus((key == Key::Right) != (FlowDirection() == Xaml::FlowDirection::RightToLeft)));
        if (!args.Handled()) Control::OnKeyDown(args);
    }

    bool TabView::move_focus(bool forward)
    {
        if (!XamlRoot()) return false;
        auto current = Input::FocusManager::GetFocusedElement(XamlRoot()).try_as<Controls::Control>();
        std::vector<Controls::Control> order;
        auto append = [&](Controls::Control const& control)
        {
            if (control && control.IsEnabled() && control.Visibility() == Xaml::Visibility::Visible) order.push_back(control);
        };
        for (int32_t i = 0; i < int32_t(TabItems().Size()); ++i)
            if (auto tab = tab_at(i); tab && enabled_at(i))
            {
                append(tab);
                append(get_self<TabViewItem>(tab)->closeButton.get());
            }
        append(add.get());
        auto found = std::find(order.begin(), order.end(), current);
        if (found == order.end()) return false;
        auto count = int32_t(order.size());
        auto next = order[(int32_t(found - order.begin()) + count + (forward ? 1 : -1)) % count];
        auto stop = next.IsTabStop();
        next.IsTabStop(true);
        auto result = next.Focus(Xaml::FocusState::Keyboard);
        next.IsTabStop(stop);
        return result;
    }

    void TabView::move_to(Tab const& tab, int32_t target)
    {
        auto view = strip.get();
        if (!view || !CanReorderTabs()) return;
        auto old = view.IndexFromContainer(tab);
        if (old < 0 || target == old || target < 0 || target >= int32_t(view.Items().Size())) return;
        auto items = TabItemsSource() ? TabItemsSource().try_as<Vector>() : TabItems();
        if (!items) return;
        auto value = items.GetAt(old);
        items.RemoveAt(old);
        items.InsertAt(target, value);
        SelectedIndex(target);
    }

    void TabView::reorder(Tab const& tab, bool forward)
    {
        if (auto view = strip.get())
        {
            auto target = view.IndexFromContainer(tab) + (forward ? 1 : -1);
            move_to(tab, target);
            if (auto next = tab_at(target)) next.Focus(Xaml::FocusState::Keyboard);
        }
    }

    void TabView::drag_start(Controls::DragItemsStartingEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnDragItemsStarting");
        if (!args.Items().Size()) return;
        auto item = args.Items().GetAt(0);
        auto tab = tab_for(item);
        dragging.set(tab);
        notify(L"Microsoft.UI.Xaml.Controls.TabView.TabDragStarting",
            make_self<TabViewTabDragStartingEventArgs>(args, item, tab).as<Controls::TabViewTabDragStartingEventArgs>());
        if (args.Cancel() || !args.Items().Size()) dragging.set(nullptr);
        update_states();
    }

    void TabView::drag_completed(Controls::DragItemsCompletedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnDragItemsCompleted");
        auto tab = dragging.get();
        dragging.set(nullptr);
        if (args.Items().Size())
        {
            auto item = args.Items().GetAt(0);
            if (!tab) tab = tab_for(item);
            if (auto view = strip.get(); view && SelectedItem()) view.ScrollIntoView(SelectedItem());
            notify(L"Microsoft.UI.Xaml.Controls.TabView.TabDragCompleted",
                make_self<TabViewTabDragCompletedEventArgs>(args, item, tab).as<Controls::TabViewTabDragCompletedEventArgs>());
            if (args.DropResult() == winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation::None)
                notify(L"Microsoft.UI.Xaml.Controls.TabView.TabDroppedOutside",
                    make_self<TabViewTabDroppedOutsideEventArgs>(item, tab).as<Controls::TabViewTabDroppedOutsideEventArgs>());
        }
        update_states();
    }

    void TabView::drag_over(Xaml::DragEventArgs const& args)
    {
        raise<Xaml::DragEventHandler>(L"Microsoft.UI.Xaml.Controls.TabView.TabStripDragOver", self(), args);
    }

    void TabView::drop(Xaml::DragEventArgs const& args)
    {
        if (!args.Handled()) raise<Xaml::DragEventHandler>(L"Microsoft.UI.Xaml.Controls.TabView.TabStripDrop", self(), args);
        external_drag(false);
    }

    void TabView::external_drag(bool value)
    {
        if (std::exchange(dragOver, value) != value) update_widths();
    }

    bool TabView::DefaultIsAddTabButtonVisible() { return true; }

    bool TabView::DefaultCanReorderTabs() { return true; }

    bool TabView::DefaultAllowDropTabs() { return true; }

    int32_t TabView::DefaultSelectedIndex() { return 0; }
}
#endif

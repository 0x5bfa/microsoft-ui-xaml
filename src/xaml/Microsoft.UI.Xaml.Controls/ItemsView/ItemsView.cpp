// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_ITEMSVIEWNAVIGATION)
    ItemsView::Rect ItemsView::item_bounds(Visual const& element)
    {
        auto size = element.RenderSize();
        return element.TransformToVisual(repeater()).TransformBounds({ 0, 0, size.Width, size.Height });
    }

    bool ItemsView::TryGetItemIndex(double x, double y, int32_t& index)
    {
        index = nearest(x, y, false);
        return index >= 0;
    }

    int32_t ItemsView::nearest(double x, double y, bool focusable, bool railX, bool railY)
    {
        auto part = repeater();
        auto scroll = ScrollView();
        if (!part || !scroll) return -1;
        auto layout = Layout();
        auto order = layout ? layout.IndexBasedLayoutOrientation() : Order::None;
        double zoom = scroll.ZoomFactor();
        double targetX = railX ? navigationPoint.X * zoom :
            std::clamp(scroll.HorizontalOffset() + scroll.ViewportWidth() * x, 0., scroll.ExtentWidth() * zoom);
        double targetY = railY ? navigationPoint.Y * zoom :
            std::clamp(scroll.VerticalOffset() + scroll.ViewportHeight() * y, 0., scroll.ExtentHeight() * zoom);
        int32_t result = -1;
        std::pair<double, double> best{ INFINITY, INFINITY };
        for (auto const& child : node(part).children())
        {
            int32_t index = part.GetElementIndex(child);
            if (index < 0 || (focusable && !focusable_item(child))) continue;
            auto rect = item_bounds(child);
            auto dx = std::abs((rect.X + rect.Width * (railX ? .5 : x <= .5 ? 0. : 1.)) * zoom - targetX);
            auto dy = std::abs((rect.Y + rect.Height * (railY ? .5 : y <= .5 ? 0. : 1.)) * zoom - targetY);
            // Index-based layouts prefer a matching row or column. Free-form
            // layouts compare the squared distance to the requested corner.
            auto score = order == Order::TopToBottom ? std::pair{ dx, dy } :
                order == Order::LeftToRight ? std::pair{ dy, dx } : std::pair{ dx * dx + dy * dy, 0. };
            if (score < best)
            {
                best = score;
                result = index;
            }
        }
        return result;
    }

    void ItemsView::update_reference(bool force)
    {
        auto part = repeater();
        auto index = CurrentItemIndex();
        auto child = part && index >= 0 ? part.TryGetElement(index) : nullptr;
        if (!child) referenceIndex = -1;
        else if (force || referenceIndex < 0 || !part.TryGetElement(referenceIndex)) referenceIndex = index;
        Point next{ -1, -1 };
        if (referenceIndex >= 0)
        {
            auto rect = item_bounds(part.TryGetElement(referenceIndex));
            next = { rect.X + rect.Width / 2, rect.Y + rect.Height / 2 };
        }
        if (navigationPoint != next)
        {
            navigationPoint = next;
            Hooks::notify(self().as<Controls::ItemsView>());
        }
    }

    void ItemsView::getting_focus(Visual const& element, Input::GettingFocusEventArgs const& args)
    {
        if (args.FocusState() != Xaml::FocusState::Keyboard) return;
        auto part = repeater();
        if (!part) return;
        auto index = part.GetElementIndex(element);
        if (index < 0) return;
        auto old = args.OldFocusedElement().try_as<Visual>();
        while (old && old != part) old = node(old).visual_parent();
        bool entering = !old;
        auto target = CurrentItemIndex();
        if (entering && index != target)
        {
            auto direction = args.Direction();
            using Direction = Input::FocusNavigationDirection;
            if (target < 0 && (direction == Direction::Next || direction == Direction::Previous))
            {
                auto selected = model().SelectedIndex();
                if (selected && SelectionMode() == Mode::Single && TabNavigation() == Input::KeyboardNavigationMode::Once &&
                    focusable_item(model().SelectedItem().try_as<Visual>())) target = selected.GetAt(0);
                else
                {
                    auto edge = direction == Direction::Next ? 0. : 1.;
                    target = nearest(edge, edge, true);
                }
            }
            if (target >= 0 && target < count() && target != index)
            {
                if (!part.TryGetElement(target)) bring(target, nullptr, false);
                auto child = part.TryGetElement(target);
                if (focusable_item(child) && args.TrySetNewFocusedElement(child))
                {
                    current.get().Select(target);
                    update_reference(true);
                    return;
                }
            }
        }
        current.get().Select(index);
        update_reference(!navigating);
        if (!entering) interact(index, Trigger::EnterKey, true);
    }

    void ItemsView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !IsEnabled()) return;
        if (args.Key() == Key::A && (GetKeyState(VK_CONTROL) & 0x8000) &&
            (SelectionMode() == Mode::Multiple || SelectionMode() == Mode::Extended))
        {
            SelectAll();
            args.Handled(true);
        }
    }

    void ItemsView::navigate(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !enabled()) return;
        auto key = args.Key();
        switch (key)
        {
        case Key::Left: case Key::Right: case Key::Up: case Key::Down:
        case Key::PageUp: case Key::PageDown: case Key::Home: case Key::End: break;
        default: return;
        }
        auto opposite = [](Key a, Key b)
        {
            return (a == Key::Left && b == Key::Right) || (a == Key::Up && b == Key::Down) ||
                (a == Key::PageUp && b == Key::PageDown) || (a == Key::Home && b == Key::End);
        };
        if (!keys.empty() && (opposite(keys.back(), key) || opposite(key, keys.back())))
        {
            keys.pop_back();
            args.Handled(true);
            return;
        }
        if (key == Key::Home || key == Key::End) keys.clear();
        if (keys.size() < 4 || args.KeyStatus().RepeatCount <= 1) keys.push_back(key);
        args.Handled(scrolling || navigating || drain_keys());
    }

    bool ItemsView::drain_keys()
    {
        if (navigating) return false;
        navigating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ navigating };
        bool moved = false;
        while (!keys.empty() && !scrolling)
        {
            auto key = keys.front();
            keys.pop_front();
            moved |= move_focus(key);
        }
        return moved;
    }

    int32_t ItemsView::neighbor(Key key, int32_t index)
    {
        auto part = repeater();
        if (!part || !count()) return -1;
        bool horizontal = key == Key::Left || key == Key::Right;
        bool previous = key == Key::Left || key == Key::Up || key == Key::Home || key == Key::PageUp;
        if (horizontal && FlowDirection() == Xaml::FlowDirection::RightToLeft) previous = !previous;
        auto layout = Layout();
        auto order = layout ? layout.IndexBasedLayoutOrientation() : Order::None;
        bool page = key == Key::PageUp || key == Key::PageDown;
        bool edge = key == Key::Home || key == Key::End;
        if (page)
        {
            auto scroll = ScrollView();
            if (!scroll) return -1;
            bool vertical = order == Order::LeftToRight || scroll.ScrollableHeight() > 0;
            double ratio = previous ? 0. : 1.;
            for (int pass = 0; pass < 2; ++pass)
            {
                auto next = vertical ? nearest(.5, ratio, true, true, false) : nearest(ratio, .5, true, false, true);
                if (next >= 0 && next != index) return next;
                ratio += previous ? -1 : 1;
            }
        }
        if (edge || page || index < 0 || (horizontal ? order == Order::LeftToRight : order == Order::TopToBottom))
        {
            int step = previous ? -1 : 1;
            int next = index + step;
            if (edge || index < 0)
            {
                next = previous ? 0 : count() - 1;
                step = previous ? 1 : -1;
            }
            for (; next >= 0 && next < count(); next += step)
            {
                auto child = part.GetOrCreateElement(next);
                if (focusable_item(child)) return next;
            }
            return -1;
        }

        auto from = part.TryGetElement(index);
        if (!from) return -1;
        auto here = item_bounds(from);
        double main = horizontal ? here.X + here.Width / 2. : here.Y + here.Height / 2.;
        double cross = horizontal ? navigationPoint.Y : navigationPoint.X;
        std::pair<double, double> best{ INFINITY, INFINITY };
        int32_t result = -1;
        for (auto const& child : node(part).children())
        {
            if (child == from || !focusable_item(child)) continue;
            auto rect = item_bounds(child);
            double dx = rect.X + rect.Width / 2., dy = rect.Y + rect.Height / 2.;
            double delta = ((horizontal ? dx : dy) - main) * (previous ? -1 : 1);
            if (delta <= 0) continue;
            double deviation = std::abs((horizontal ? dy : dx) - cross);
            auto score = order == Order::None ? std::pair{ delta * delta + deviation * deviation, 0. } :
                std::pair{ delta, deviation };
            if (score < best)
            {
                best = score;
                result = part.GetElementIndex(child);
            }
        }
        return result;
    }

    bool ItemsView::move_focus(Key key)
    {
        auto previous = CurrentItemIndex();
        auto index = neighbor(key, previous);
        if (index < 0 || index == previous) return false;
        auto part = repeater();
        if (!part || index >= count()) return false;
        Xaml::BringIntoViewOptions options;
        if (key == Key::Home || key == Key::End)
        {
            double ratio = key == Key::Home ? 0. : 1.;
            options.HorizontalAlignmentRatio(ratio);
            options.VerticalAlignmentRatio(ratio);
        }
        bring(index, options, false);
        auto child = part.TryGetElement(index);
        if (!child || !child.Focus(Xaml::FocusState::Keyboard)) return false;
        if (CurrentItemIndex() != index) current.get().Select(index);
        auto order = Layout() ? Layout().IndexBasedLayoutOrientation() : Order::None;
        bool reset = key == Key::Home || key == Key::End || order == Order::None ||
            (order == Order::LeftToRight && (key == Key::Left || key == Key::Right)) ||
            (order == Order::TopToBottom && (key == Key::Up || key == Key::Down));
        update_reference(reset);
        return true;
    }

    void ItemsView::finish_bring()
    {
        ++requestGeneration;
        if (rendering) Media::CompositionTarget::Rendering(std::exchange(rendering, event_token{}));
        scrollId = -1;
        bringTarget = nullptr;
        if (!std::exchange(scrolling, false)) return;
        if (auto scroll = ScrollView())
        {
            scroll.HorizontalAnchorRatio(anchorX);
            scroll.VerticalAnchorRatio(anchorY);
        }
    }

    void ItemsView::retain_anchor()
    {
        // Allow post-scroll layout to settle before releasing the anchor.
        frames = navigating || !keys.empty() ? 1 : 4;
        if (rendering) return;
        rendering = Media::CompositionTarget::Rendering([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get(); view && --view->frames == 0)
            {
                view->finish_bring();
                view->drain_keys();
            }
        });
    }

    void ItemsView::StartBringItemIntoView(int32_t index, Xaml::BringIntoViewOptions const& options)
    {
        bring(index, options, true);
    }

    void ItemsView::bring(int32_t index, Xaml::BringIntoViewOptions const& options, bool strict)
    {
        const auto invalid = HRESULT_FROM_WIN32(ERROR_INVALID_OPERATION);
        auto part = repeater();
        if (!part || !part.ItemsSourceView())
        {
            if (strict) throw hresult_error(invalid, part ? L"ItemsSource does not have a value." : L"ItemsRepeater part is not available.");
            return;
        }
        if (index < 0 || index >= count())
        {
            if (strict) throw hresult_out_of_bounds(L"Index is out of bounds.");
            return;
        }
        finish_bring();
        auto generation = requestGeneration;
        auto target = part.GetOrCreateElement(index);
        auto scroll = ScrollView();
        try
        {
            if (scroll)
            {
                anchorX = scroll.HorizontalAnchorRatio();
                anchorY = scroll.VerticalAnchorRatio();
                scrolling = true;
                scroll.HorizontalAnchorRatio(NAN);
                scroll.VerticalAnchorRatio(NAN);
            }
            part.InvalidateMeasure();
            target.UpdateLayout();
            if (generation != requestGeneration) return;
            if (part != repeater() || index >= count())
            {
                finish_bring();
                if (strict) throw hresult_error(invalid, L"Index is out of bounds.");
                return;
            }
            if (part.GetElementIndex(target) != index)
            {
                target = part.GetOrCreateElement(index);
                if (part.GetElementIndex(target) != index)
                {
                    finish_bring();
                    if (strict) throw hresult_error(invalid, L"ItemsView is not parented.");
                    return;
                }
                if (options) options.AnimationDesired(false);
            }
            if (scroll)
            {
                scroll.HorizontalAnchorRatio(.5);
                scroll.VerticalAnchorRatio(.5);
                bringTarget = target;
            }
            if (options) target.StartBringIntoView(options);
            else target.StartBringIntoView();

            // A removed, collapsed, or detached target may never reach a presenter.
            // The routed request is queued first on this same dispatcher.
            auto release = [weak = get_weak(), generation]
            {
                if (auto view = weak.get(); view && view->requestGeneration == generation && view->scrollId < 0)
                {
                    view->finish_bring();
                    view->drain_keys();
                }
            };
            if (auto queue = DispatcherQueue(); !queue || !queue.TryEnqueue(release)) release();
        }
        catch (...)
        {
            if (generation == requestGeneration) finish_bring();
            throw;
        }
    }
#elif defined(WINUI_XAML_FROM_ITEMSVIEWSELECTION)
    ItemsView::Peer ItemsView::OnCreateAutomationPeer()
    {
        return Automation::Peers::ItemsViewAutomationPeer(self().as<Controls::ItemsView>());
    }

    bool ItemsView::IsSelected(int32_t index)
    {
        auto selected = model().IsSelected(index);
        return selected && selected.Value();
    }

    void ItemsView::InvertSelection()
    {
        if (!repeater()) return;
        auto selected = model().SelectedIndices();
        // Work from the end so that changing higher indices never invalidates
        // lower positions in the selected view.
        auto last = count() - 1;
        auto selectRange = [&](int32_t first)
        {
            if (first <= last)
                model().SelectRange(Controls::IndexPath::CreateFrom(first), Controls::IndexPath::CreateFrom(last));
        };
        for (auto i = selected.Size(); i > 0; --i)
        {
            auto item = selected.GetAt(i - 1);
            auto index = item.GetAt(0);
            selectRange(index + 1);
            model().DeselectAt(item);
            last = index - 1;
        }
        selectRange(0);
    }

    void ItemsView::configure(Item const& item, bool clear)
    {
        auto mode = SelectionMode();
        if (bool(item.CanUserInvoke() & InvokeMode::Auto))
            item.CanUserInvoke(clear ? InvokeMode::Auto : InvokeMode::Auto |
                (IsItemInvokedEnabled() ? InvokeMode::UserCanInvoke : InvokeMode::UserCannotInvoke));
        if (bool(item.MultiSelectMode() & Multi::Auto))
            item.MultiSelectMode(clear ? Multi::Auto : Multi::Auto |
                (mode == Mode::Extended ? Multi::Extended : mode == Mode::Multiple ? Multi::Multiple : Multi::Single));
        if (bool(item.CanUserSelect() & SelectMode::Auto))
            item.CanUserSelect(clear ? SelectMode::Auto : SelectMode::Auto |
                (mode == Mode::None ? SelectMode::UserCannotSelect : SelectMode::UserCanSelect));
    }

    void ItemsView::prepare_item(Visual const& element, int32_t index)
    {
        auto item = element.try_as<Item>();
        if (!item) throw hresult_invalid_argument(L"ItemTemplate's root element must be an ItemContainer.");
        if (subscriptions.contains(get_abi(item))) return;
        configure(item);
        if (item.IsSelected() && !IsSelected(index) && SelectionMode() != Mode::None) Select(index);
        item.IsSelected(IsSelected(index));
        AP::SetPositionInSet(item, index + 1);
        AP::SetSizeOfSet(item, count());
        auto part = repeater();
        if (!part || part.GetElementIndex(item) != index) return;

        auto sub = std::make_unique<Subscription>();
        sub->item = item;
        auto weak = get_weak();
        sub->key = item.KeyDown(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->navigate(args);
        });
        sub->focus = item.GettingFocus(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto view = weak.get()) view->getting_focus(sender, args);
        });
        sub->invoked = item.ItemInvoked(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto view = weak.get()) view->invoke_item(sender, args);
        });
        sub->selected = item.RegisterPropertyChangedCallback(Item::IsSelectedProperty(),
            [weak](Xaml::DependencyObject const& sender, auto const&)
        {
            if (auto view = weak.get()) view->selected_changed(sender.as<Item>());
        });
        subscriptions.emplace(get_abi(item), std::move(sub));
    }

    void ItemsView::clear_item(Visual const& element)
    {
        auto item = element.try_as<Item>();
        if (!item) return;
        subscriptions.erase(get_abi(item));
        if (bringTarget.get() == element) finish_bring();
        configure(item, true);
        item.IsSelected(false);
        item.ClearValue(AP::PositionInSetProperty());
        item.ClearValue(AP::SizeOfSetProperty());
    }

    void ItemsView::deselect_preserving_anchor(int32_t index)
    {
        auto anchorIndex = model().AnchorIndex();
        Deselect(index);
        if (anchorIndex) model().AnchorIndex(anchorIndex);
    }

    void ItemsView::selected_changed(Item const& item)
    {
        auto part = repeater();
        auto index = part ? part.GetElementIndex(item) : -1;
        if (index < 0 || index >= count() || IsSelected(index) == item.IsSelected()) return;
        if (!item.IsSelected()) deselect_preserving_anchor(index);
        else if (SelectionMode() == Mode::None) item.IsSelected(false);
        else Select(index);
    }

    void ItemsView::selection_changed()
    {
        if (get_self<SelectionModel>(model())->SelectionInvalidatedDueToCollectionChange())
        {
            // source_changed runs after ItemsRepeater has reindexed its children.
            pendingSelection = true;
            return;
        }
        sync_selection();
    }

    void ItemsView::sync_selection()
    {
        pendingSelection = false;
        update(SelectedItemDescriptor, Source::Local, model().SelectedItem());
        if (auto part = repeater())
        {
            for (auto const& child : node(part).children())
            {
                auto item = child.try_as<Item>();
                auto index = part.GetElementIndex(child);
                if (!item || index < 0 || index >= count()) continue;
                bool selected = IsSelected(index);
                if (selected && interacting && bool(item.CanUserSelect() & SelectMode::UserCannotSelect))
                    deselect_preserving_anchor(index);
                else if (item.IsSelected() != selected) item.IsSelected(selected);
            }
        }
        using Event = Automation::Peers::AutomationEvents;
        if (Automation::Peers::AutomationPeer::ListenerExists(Event::SelectionPatternOnInvalidated))
            if (auto target = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                target.RaiseAutomationEvent(Event::SelectionPatternOnInvalidated);
        using Args = Controls::ItemsViewSelectionChangedEventArgs;
        raise<ViewHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsView.SelectionChanged",
            self().as<Controls::ItemsView>(), make<ItemsViewSelectionChangedEventArgs>());
    }

    void ItemsView::invoke_item(Item const& item, Controls::ItemContainerInvokedEventArgs const& args)
    {
        auto trigger = args.InteractionTrigger();
        if (trigger == Trigger::PointerPressed) return;
        auto part = repeater();
        auto index = part ? part.GetElementIndex(item) : -1;
        if (index < 0 || index >= count()) return;
        bool handled = args.Handled();
        if (trigger == Trigger::PointerReleased || trigger == Trigger::SpaceKey || trigger == Trigger::EnterKey)
        {
            current.get().Select(index);
            update_reference(true);
            bool pointer = trigger == Trigger::PointerReleased;
            handled |= item.Focus(pointer ? Xaml::FocusState::Pointer : Xaml::FocusState::Keyboard);
            if (pointer) bring(index, nullptr, false);
            if (part.GetElementIndex(item) == index) interact(index, trigger, false);
        }
        bool none = SelectionMode() == Mode::None;
        bool invokeAllowed = none ? trigger != Trigger::DoubleTap : trigger != Trigger::Tap && trigger != Trigger::SpaceKey;
        auto permitted = item.CanUserInvoke() & (InvokeMode::UserCannotInvoke | InvokeMode::UserCanInvoke);
        if (!args.Handled() && trigger != Trigger::PointerReleased && invokeAllowed && IsItemInvokedEnabled() &&
            permitted == InvokeMode::UserCanInvoke && part.GetElementIndex(item) == index && index < count())
        {
            using Args = Controls::ItemsViewItemInvokedEventArgs;
            auto data = sourceView.get().GetAt(index);
            raise<ViewHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsView.ItemInvoked",
                self().as<Controls::ItemsView>(), make<ItemsViewItemInvokedEventArgs>(data));
        }
        args.Handled(handled);
    }

    void ItemsView::interact(int32_t index, Trigger trigger, bool focus)
    {
        auto mode = SelectionMode();
        if (mode == Mode::None || index < 0 || index >= count()) return;
        bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        struct Restore
        {
            bool& value;
            bool old;
            ~Restore() { value = old; }
        } restore{ interacting, std::exchange(interacting, true) };
        auto selected = model();
        auto path = Controls::IndexPath::CreateFrom(index);
        auto toggle = [&]
        {
            if (IsSelected(index)) selected.DeselectAt(path);
            else selected.SelectAt(path);
        };
        if (mode == Mode::Single)
        {
            if (!ctrl) selected.SelectAt(path);
            else if (!focus) toggle();
        }
        else if (mode == Mode::Multiple)
        {
            if (!shift)
            {
                if (!focus) toggle();
                return;
            }
            if (auto start = selected.AnchorIndex())
            {
                bool anchorSelected = IsSelected(start.GetAt(0));
                if (focus || anchorSelected != IsSelected(index))
                {
                    if (anchorSelected) selected.SelectRangeFromAnchorTo(path);
                    else selected.DeselectRangeFromAnchorTo(path);
                }
            }
        }
        else if (shift)
        {
            if (auto start = selected.AnchorIndex())
            {
                if (!(ctrl && focus))
                {
                    selected.ClearSelection();
                    selected.AnchorIndex(start);
                }
                selected.SelectRangeFromAnchorTo(path);
            }
        }
        else if (ctrl)
        {
            if (!focus) toggle();
        }
        else if (focus || !IsSelected(index))
        {
            selected.ClearSelection();
            selected.SelectAt(path);
        }
        else if (trigger != Trigger::EnterKey)
        {
            if (selected.SelectedIndices().Size() > 1)
            {
                get_self<SelectionModel>(selected)->ClearSelection(false, false);
                selected.SelectAt(path);
            }
            else selected.AnchorIndex(path);
        }
    }
#else
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsView/ItemsView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml/DataTemplate/DataTemplate.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace vectors = winrt::Windows::Foundation::Collections;
        using Object = mux::runtime::Object;
        using AP = Automation::AutomationProperties;

        // Native typed vectors need an object view. Forward individual edits so that
        // an insertion does not reset selection or recreate the entire visual tree.
        template<class T>
        Object adapt_items(Object const& source, std::shared_ptr<void>& subscription)
        {
            auto iterable = source.try_as<vectors::IIterable<T>>();
            if (!iterable) return nullptr;
            auto mirror = make_self<ItemCollection>().as<vectors::IVector<Object>>();
            auto copy = [](vectors::IVector<Object> const& target, vectors::IIterable<T> const& values)
            {
                std::vector<Object> snapshot;
                for (auto const& value : values) snapshot.push_back(box_value(value));
                target.ReplaceAll(snapshot);
            };
            copy(mirror, iterable);
            if (auto observable = source.try_as<vectors::IObservableVector<T>>())
            {
                auto token = observable.VectorChanged(auto_revoke, [weak = make_weak(mirror), copy](
                    vectors::IObservableVector<T> const& sender, vectors::IVectorChangedEventArgs const& args)
                {
                    auto target = weak.get();
                    if (!target) return;
                    auto items = sender.template as<vectors::IVector<T>>();
                    auto index = args.Index();
                    using Change = vectors::CollectionChange;
                    switch (args.CollectionChange())
                    {
                    case Change::ItemInserted: target.InsertAt(index, box_value(items.GetAt(index))); break;
                    case Change::ItemChanged: target.SetAt(index, box_value(items.GetAt(index))); break;
                    case Change::ItemRemoved: target.RemoveAt(index); break;
                    default: copy(target, items); break;
                    }
                });
                subscription = std::make_shared<decltype(token)>(std::move(token));
            }
            return mirror;
        }

        Object source_for_view(Object const& value, std::shared_ptr<void>& subscription)
        {
            if (!value || value.try_as<Controls::ItemsSourceView>() || value.try_as<vectors::IIterable<Object>>() ||
                value.try_as<Interop::IBindableIterable>()) return value;
            if (auto adapted = adapt_items<Controls::SelectorBarItem>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<Controls::ItemContainer>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<hstring>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<int32_t>(value, subscription)) return adapted;
            if (auto adapted = adapt_items<double>(value, subscription)) return adapted;
            return value;
        }
    }

    ItemsView::ItemsView()
    {
        Model selected, focused;
        selection.set(selected);
        current.set(focused);
        selected.SingleSelect(true);
        focused.SingleSelect(true);
        selected.SelectionChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->selection_changed();
        });
        focused.SelectionChanged([weak = get_weak()](Model const& sender, auto const&)
        {
            if (auto view = weak.get())
            {
                auto index = sender.SelectedIndex();
                view->update(CurrentItemIndexDescriptor, Source::Local, box_value(index ? index.GetAt(0) : -1));
            }
        });
    }

    ItemsView::~ItemsView()
    {
        try
        {
            if (rendering) Media::CompositionTarget::Rendering(rendering);
            collection.revoke();
            subscriptions.clear();
            if (saved)
                if (auto scroll = ScrollView())
                {
                    if (auto presenter = scroll.ScrollPresenter()) presenter.VerticalScrollController(savedController.get());
                    scroll.VerticalScrollBarVisibility(savedVisibility);
                }
        }
        catch (...) { /* The presenter may already be disconnected during teardown. */ }
    }

    ItemsView::Subscription::~Subscription()
    {
        try
        {
            if (auto container = item.get(); container && selected)
                container.UnregisterPropertyChangedCallback(Item::IsSelectedProperty(), selected);
        }
        catch (...) { /* A recycled element can be disconnected before its owner. */ }
    }

    ItemsView::Visual ItemsView::default_content()
    {
        update(IsTabStopDescriptor, Source::Style, box_value(false));
        update(TabNavigationDescriptor, Source::Style, box_value(Input::KeyboardNavigationMode::Once));
        update(TabFocusNavigationDescriptor, Source::Style, box_value(Input::KeyboardNavigationMode::Once));
        update(XYFocusKeyboardNavigationDescriptor, Source::Style, box_value(Input::XYFocusKeyboardNavigationMode::Disabled));
        if (!Layout()) update(LayoutDescriptor, Source::Style, Controls::StackLayout{});
        Repeater part;
        part.Name(L"PART_ItemsRepeater");
        part.HorizontalCacheLength(0);
        part.VerticalAlignment(Xaml::VerticalAlignment::Top);
        part.XYFocusKeyboardNavigation(XYFocusKeyboardNavigation());

        Scroll scroll;
        scroll.Name(L"PART_ScrollView");
        get_self<Xaml::implementation::FrameworkElement>(scroll.as<Element>())->scopeRoot = true;
        scroll.HorizontalAnchorRatio(NAN);
        scroll.TabNavigation(TabNavigation());
        scroll.XYFocusKeyboardNavigation(XYFocusKeyboardNavigation());
        scroll.Content(part);
        template_binding(scroll, Controls::Control::BackgroundProperty(), BackgroundProperty());
        template_binding(scroll, Controls::Control::BorderBrushProperty(), BorderBrushProperty());
        template_binding(scroll, Controls::Control::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(scroll, Controls::Control::CornerRadiusProperty(), CornerRadiusProperty());
        return scroll;
    }

    void ItemsView::detach()
    {
        keys.clear();
        finish_bring();
        completed.revoke();
        bringing.revoke();
        anchor.revoke();
        prepared.revoke();
        shifted.revoke();
        clearing.revoke();
        if (auto part = repeater())
        {
            for (auto const& child : node(part).children()) clear_item(child);
            part.ClearValue(Repeater::ItemsSourceProperty());
            part.ClearValue(Repeater::ItemTemplateProperty());
            part.ClearValue(Repeater::LayoutProperty());
        }
        subscriptions.clear();
        items = nullptr;
        if (auto scroll = ScrollView(); scroll && saved)
        {
            if (auto presenter = scroll.ScrollPresenter()) presenter.VerticalScrollController(savedController.get());
            scroll.VerticalScrollBarVisibility(savedVisibility);
        }
        // A controller change can synchronously call apply_controller again.
        // Clear the old part before dropping its inherited controller.
        saved = false;
        savedController.set(nullptr);
        update(ScrollViewDescriptor, Source::Local, Object{ nullptr });
        update(VerticalScrollControllerDescriptor, Source::Inherited, std::nullopt);
    }

    void ItemsView::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"OnApplyTemplate");
        if (repeater() || ScrollView()) detach();
        Control::OnApplyTemplate();
        auto scroll = GetTemplateChild(L"PART_ScrollView").try_as<Scroll>();
        if (scroll)
        {
            scroll.ApplyTemplate();
            update(ScrollViewDescriptor, Source::Local, scroll);
            anchor = scroll.AnchorRequested(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto view = weak.get())
                    if (auto target = view->bringTarget.get(); target && target.Visibility() == Xaml::Visibility::Visible)
                        if (auto part = view->repeater(); part && part.GetElementIndex(target) >= 0)
                            args.AnchorElement(target);
            });
            bringing = scroll.BringingIntoView(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto view = weak.get(); view && view->scrolling && args.RequestEventArgs() &&
                    args.RequestEventArgs().TargetElement() == view->bringTarget.get())
                    view->scrollId = args.CorrelationId();
            });
            completed = scroll.ScrollCompleted(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto view = weak.get(); view && view->scrolling && args.CorrelationId() == view->scrollId)
                {
                    view->retain_anchor();
                }
            });
            apply_controller();
        }
        auto part = GetTemplateChild(L"PART_ItemsRepeater").try_as<Repeater>();
        if (!part && scroll)
            if (auto content = scroll.Content().try_as<Repeater>(); content && content.Name() == L"PART_ItemsRepeater") part = content;
        if (!part) return;
        items = part;
        prepared = part.ElementPrepared(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->prepare_item(args.Element(), args.Index());
        });
        clearing = part.ElementClearing(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->clear_item(args.Element());
        });
        shifted = part.ElementIndexChanged(auto_revoke, [](auto const&, auto const& args)
        {
            AP::SetPositionInSet(args.Element(), args.NewIndex() + 1);
        });
        if (Layout()) part.Layout(Layout());
        part.Margin(Padding());
        part.ItemTransitionProvider(ItemTransitionProvider());
        bind_source();
        for (auto const& child : node(part).children()) prepare_item(child, part.GetElementIndex(child));
    }

    void ItemsView::apply_controller()
    {
        auto scroll = ScrollView();
        if (!scroll) return;
        auto presenter = scroll.ScrollPresenter();
        if (!presenter) return;
        if (!saved)
        {
            savedController.set(presenter.VerticalScrollController());
            savedVisibility = scroll.VerticalScrollBarVisibility();
            saved = true;
            update(VerticalScrollControllerDescriptor, Source::Inherited, savedController.get());
        }
        auto controller = VerticalScrollController();
        scroll.VerticalScrollBarVisibility(controller == savedController.get() ? savedVisibility :
            Controls::ScrollingScrollBarVisibility::Hidden);
        presenter.VerticalScrollController(controller);
    }

    void ItemsView::changing_root(bool entering)
    {
        Control::changing_root(entering);
        if (entering) apply_controller();
        else
        {
            keys.clear();
            finish_bring();
            update_reference(true);
        }
    }

    ItemsView::Size ItemsView::ArrangeOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"ArrangeOverride", true);
        auto result = Control::ArrangeOverride(size);
        if (!saved) apply_controller();
        update_reference();
        return result;
    }

    void ItemsView::set_source()
    {
        collection.revoke();
        sourceSubscription.reset();
        pendingSelection = false;
        auto data = source_for_view(ItemsSource(), sourceSubscription);
        auto view = data.try_as<Controls::ItemsSourceView>();
        if (data && !view) view = Controls::ItemsSourceView(data);
        sourceView.set(view);
        if (auto part = repeater()) part.ItemsSource(view);
        // Use the same snapshot for both models. Subscribe the view last so
        // shifted indices are in place before synchronizing realized containers.
        model().Source(view);
        current.get().Source(view);
        bind_source();
    }

    void ItemsView::bind_source()
    {
        collection.revoke();
        auto view = sourceView.get();
        if (auto part = repeater())
        {
            part.ItemsSource(view);
            ensure_template();
        }
        if (view)
            collection = view.CollectionChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->source_changed();
            });
    }

    void ItemsView::ensure_template()
    {
        auto part = repeater();
        if (!part || changingTemplate) return;
        auto factory = ItemTemplate();
        auto implicit = implicitTemplate.get();
        if (!factory || factory == implicit)
        {
            auto view = sourceView.get();
            if (view && view.Count() && !view.GetAt(0).try_as<Visual>())
            {
                if (!implicit)
                {
                    Xaml::DataTemplate blueprint;
                    get_self<Xaml::implementation::DataTemplate>(blueprint)->build = []() -> Visual
                    {
                        Item container;
                        Controls::TextBlock text;
                        container.Child(text);
                        container.RegisterPropertyChangedCallback(Xaml::FrameworkElement::DataContextProperty(),
                            [weak = make_weak(text)](Xaml::DependencyObject const& sender, auto const&)
                        {
                            if (auto label = weak.get()) label.Text(mux::runtime::item_text(sender.as<Item>().DataContext()));
                        });
                        return container;
                    };
                    implicit = blueprint.as<Xaml::IElementFactory>();
                    implicitTemplate.set(implicit);
                }
                factory = implicit;
            }
            else factory = nullptr;
            if (factory != ItemTemplate())
            {
                changingTemplate = true;
                try { ItemTemplate(factory); }
                catch (...) { changingTemplate = false; throw; }
                changingTemplate = false;
            }
        }
        part.ItemTemplate(ItemTemplate());
    }

    void ItemsView::source_changed()
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"OnItemsSourceChanged");
        if (pendingSelection) sync_selection();
        ensure_template();
        referenceIndex = -1;
        if (auto part = repeater())
            for (auto const& child : node(part).children()) AP::SetSizeOfSet(child, count());
    }

    int32_t ItemsView::count()
    {
        auto view = sourceView.get();
        return view ? view.Count() : 0;
    }

    void ItemsView::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"ItemsView", L"OnPropertyChanged", true, key.name);
        if (&key == &TemplateDescriptor) detach();
        Control::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor) set_source();
        else if (&key == &ItemTemplateDescriptor) ensure_template();
        else if (&key == &VerticalScrollControllerDescriptor) apply_controller();
        else if (&key == &SelectionModeDescriptor || &key == &IsItemInvokedEnabledDescriptor)
        {
            if (&key == &SelectionModeDescriptor)
            {
                model().SingleSelect(SelectionMode() == Mode::Single);
                if (SelectionMode() == Mode::None) DeselectAll();
            }
            if (auto part = repeater())
                for (auto const& child : node(part).children())
                    if (auto item = child.try_as<Item>()) configure(item);
        }
        else if (auto part = repeater())
        {
            if (&key == &LayoutDescriptor) part.Layout(Layout());
            if (&key == &PaddingDescriptor) part.Margin(Padding());
            if (&key == &ItemTransitionProviderDescriptor) part.ItemTransitionProvider(ItemTransitionProvider());
        }
    }

    ItemsView::View ItemsView::SelectedItems() { return model().SelectedItems(); }

    void ItemsView::Select(int32_t index) { model().Select(index); }

    void ItemsView::Deselect(int32_t index) { model().Deselect(index); }

    void ItemsView::SelectAll() { model().SelectAllFlat(); }

    void ItemsView::DeselectAll() { model().ClearSelection(); }

    Xaml::Thickness ItemsView::inset() { return {}; }

    ItemsView::Model ItemsView::model() { return selection.get(); }

    ItemsView::Repeater ItemsView::repeater() { return items.get(); }

    ItemsView::Point ItemsView::reference() const { return navigationPoint; }
}
#endif

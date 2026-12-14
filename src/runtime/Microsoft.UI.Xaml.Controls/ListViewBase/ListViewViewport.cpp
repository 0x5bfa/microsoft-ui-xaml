// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    int32_t ListViewBase::first_visible()
    {
        auto target = ItemsPanelRoot();
        if (auto stack = target.try_as<Controls::ItemsStackPanel>()) return stack.FirstVisibleIndex();
        if (auto wrap = target.try_as<Controls::ItemsWrapGrid>()) return wrap.FirstVisibleIndex();
        auto scroll = viewer.get();
        if (!scroll) return Items().Size() ? 0 : -1;
        auto viewport = node(scroll).absolute();
        for (size_t i = 0; i < slots.size(); ++i)
            if (slots[i])
            {
                auto r = node(slots[i]->container.get().as<Visual>()).absolute();
                if (r.X + r.Width > viewport.X && r.Y + r.Height > viewport.Y &&
                    r.X < viewport.X + viewport.Width && r.Y < viewport.Y + viewport.Height) return int32_t(i);
            }
        return -1;
    }

    ListViewBase::Visual ListViewBase::location(Object const& item)
    {
        if (auto row = ContainerFromItem(item).try_as<Visual>()) return row;
        auto group = item.try_as<Data::ICollectionViewGroup>();
        auto value = group ? group.Group() : item;
        for (auto const& entry : groupRows)
            if (auto header = entry.header.get(); header && mux::runtime::same_item(header.Content(), value)) return header;
        if (auto host = presenter.get())
        {
            auto parts = get_self<ItemsPresenter>(host)->children();
            if (!parts.empty() && item && item == Header()) return parts.front();
            if (!parts.empty() && item && item == Footer()) return parts.back();
        }
        return nullptr;
    }

    void ListViewBase::align(Visual const& element, double offset)
    {
        auto scroll = viewer.get();
        if (!scroll || !element) return;
        auto r = node(element).absolute();
        auto viewport = node(scroll).absolute();
        if (horizontal()) scroll.ChangeView(scroll.HorizontalOffset() + r.X - viewport.X + offset, nullptr, nullptr, true);
        else scroll.ChangeView(nullptr, scroll.VerticalOffset() + r.Y - viewport.Y + offset, nullptr, true);
    }

    void ListViewBase::ScrollIntoView(Object const& item, Alignment alignment)
    {
        if (!item) return;
        auto index = index_of(item);
        if (index >= 0) bring(index, alignment);
        else if (auto target = location(item)) align(target, 0);
        else if (!panel.get())
        {
            pendingItemScroll.set(item);
            pendingAlignment = alignment;
            InvalidateArrange();
        }
    }

    void ListViewBase::bring(int32_t index, Alignment alignment)
    {
        if (index < 0 || uint32_t(index) >= Items().Size()) return;
        auto row = ContainerFromIndex(index).try_as<Visual>();
        auto scroll = viewer.get();
        if (row && scroll && row.RenderSize().Height > 0 && row.RenderSize().Width > 0)
        {
            pendingIndexScroll = -1;
            if (alignment == Alignment::Leading) align(row, 0);
            else scroll_to(index);
            return;
        }
        pendingIndexScroll = index;
        pendingAlignment = alignment;
        if (scroll && !row)
        {
            // Estimate a virtualized row's offset and refine it against the next
            // realized range. The final alignment uses the actual container bounds.
            bool across = horizontal();
            double extent = across ? scroll.ExtentWidth() : scroll.ExtentHeight();
            double viewport = across ? scroll.ViewportWidth() : scroll.ViewportHeight();
            double offset = across ? scroll.HorizontalOffset() : scroll.VerticalOffset();
            int32_t first = first_visible();
            double position = extent * index / Items().Size();
            if (first >= 0 && visibleEnd >= first && visibleStart == first)
            {
                auto step = viewport / (visibleEnd - first + 1);
                position = offset + (index - first) * step;
            }
            if (extent > viewport && viewport > 0)
            {
                if (across) scroll.ChangeView(position, nullptr, nullptr, true);
                else scroll.ChangeView(nullptr, position, nullptr, true);
            }
        }
        if (!arranging) InvalidateArrange();
    }

    ListViewBase::Size ListViewBase::ArrangeOverride(Size const& size)
    {
        auto result = Selector::ArrangeOverride(size);
        if (auto item = pendingItemScroll.get())
        {
            pendingItemScroll.set(nullptr);
            ScrollIntoView(item, pendingAlignment);
        }
        if (pendingIndexScroll >= 0) bring(pendingIndexScroll, pendingAlignment);
        if (restoredOffset) apply_restored_scroll();
        viewport_changed();
        return result;
    }

    void ListViewBase::restore_scroll(Object const& value, bool header, bool footer, double offset)
    {
        restoredItem.set(value);
        restoredOffset = offset;
        restoreHeader = header;
        restoreFooter = footer;
        if (value) ScrollIntoView(value, Alignment::Leading);
        InvalidateArrange();
        if (ItemsPanelRoot() && !arranging && !measuring) UpdateLayout();
    }

    void ListViewBase::apply_restored_scroll()
    {
        auto host = presenter.get();
        auto scroll = viewer.get();
        if (!host || !scroll) return;
        auto offset = *restoredOffset;
        Visual target{ nullptr };
        if (restoreHeader || restoreFooter)
        {
            auto parts = get_self<ItemsPresenter>(host)->children();
            if (parts.size() != 3) return;
            target = restoreHeader ? parts.front() : parts.back();
        }
        else
        {
            auto item = restoredItem.get();
            target = location(item);
            if (!target && index_of(item) >= 0) return;
            auto stack = ItemsPanelRoot().try_as<Controls::ItemsStackPanel>();
            if (stack && stack.ItemsUpdatingScrollMode() == Controls::ItemsUpdatingScrollMode::KeepLastItemInView)
                offset -= horizontal() ? scroll.ViewportWidth() : scroll.ViewportHeight();
        }
        restoredOffset.reset();
        restoredItem.set(nullptr);
        if (target) align(target, offset);
    }

    void ListViewBase::viewport_changed()
    {
        auto target = ItemsPanelRoot();
        int32_t first = first_visible(), last = int32_t(Items().Size()) - 1;
        int32_t start = 0, end = last;
        auto read = [&](auto const& host)
        {
            last = host.LastVisibleIndex();
            start = host.FirstCacheIndex();
            end = host.LastCacheIndex();
        };
        if (auto stack = target.try_as<Controls::ItemsStackPanel>()) read(stack);
        else if (auto wrap = target.try_as<Controls::ItemsWrapGrid>()) read(wrap);
        bool changed = first != visibleStart || last != visibleEnd || start != cacheStart || end != cacheEnd;
        visibleStart = first;
        visibleEnd = last;
        cacheStart = start;
        cacheEnd = end;
        auto source = ItemsSource();
        if (changed && first >= 0 && last >= first)
            if (auto ranges = source.try_as<Data::IItemsRangeInfo>())
            {
                auto tracked = single_threaded_vector<Range>();
                if (start >= 0 && end >= start) tracked.Append(Range(start, uint32_t(end - start + 1)));
                if (focusedIndex >= 0 && (focusedIndex < start || focusedIndex > end)) tracked.Append(Range(focusedIndex, 1));
                ranges.RangesChanged(Range(first, uint32_t(last - first + 1)), tracked.GetView());
            }
        if (loading || viewChanging || IncrementalLoadingTrigger() != Controls::IncrementalLoadingTrigger::Edge) return;
        auto loader = source.try_as<Data::ISupportIncrementalLoading>();
        if (!loader || !loader.HasMoreItems()) return;
        auto page = std::max(1, last - first + 1);
        auto remaining = int32_t(Items().Size()) - last - 1;
        if (remaining <= IncrementalLoadingThreshold() * page)
        {
            auto operation = LoadMoreItemsAsync();
            if (loading) pendingLoadMore.set(operation);
        }
    }

    ListViewBase::Load ListViewBase::LoadMoreItemsAsync()
    {
        auto source = ItemsSource().try_as<Data::ISupportIncrementalLoading>();
        if (!source || !source.HasMoreItems() || loading) co_return Data::LoadMoreItemsResult{};
        auto lifetime = get_strong();
        auto page = std::max(1, visibleEnd - visibleStart + 1);
        auto requested = DataFetchSize() * page;
        uint32_t count = requested > 1 ? uint32_t(std::min(requested, double(UINT32_MAX))) : 1u;
        loading = true;
        try
        {
            auto result = co_await source.LoadMoreItemsAsync(count);
            if (source == ItemsSource())
            {
                loading = false;
                pendingLoadMore.set(nullptr);
                if (result.Count) InvalidateMeasure();
            }
            co_return result;
        }
        catch (...)
        {
            if (source == ItemsSource())
            {
                loading = false;
                pendingLoadMore.set(nullptr);
            }
            throw;
        }
    }

    ListViewBase::Visual ListViewBase::animation_target(Object const& item, hstring const& name)
    {
        auto row = ContainerFromItem(item).try_as<Controls::ContentControl>();
        auto content = row ? row.ContentTemplateRoot().try_as<Element>() : nullptr;
        if (!content) return nullptr;
        return content.FindName(name).try_as<Visual>();
    }

    ListViewBase::Animation ListViewBase::PrepareConnectedAnimation(hstring const& key, Object const& item, hstring const& name)
    {
        auto target = animation_target(item, name);
        if (!target) throw hresult_invalid_argument();
        return Media::Animation::ConnectedAnimationService::GetForCurrentView().PrepareToAnimate(key, target);
    }

    winrt::Windows::Foundation::IAsyncOperation<bool> ListViewBase::TryStartConnectedAnimationAsync(
        Animation animation, Object item, hstring name)
    {
        if (!animation) throw hresult_invalid_argument();
        if (index_of(item) < 0) co_return false;
        auto lifetime = get_strong();
        ScrollIntoView(item);
        for (int pass = 0; pass < 3; ++pass)
        {
            UpdateLayout();
            if (auto target = animation_target(item, name)) co_return animation.TryStart(target);
            if (!DispatcherQueue() || pass == 2) break;
            struct NextLayout
            {
                UI::Dispatching::DispatcherQueue queue;
                bool await_ready() const noexcept { return false; }
                bool await_suspend(std::coroutine_handle<> continuation) const
                {
                    return queue.TryEnqueue([continuation] { continuation.resume(); });
                }
                void await_resume() const noexcept {}
            };
            co_await NextLayout{ DispatcherQueue() };
        }
        co_return false;
    }

    void ListViewBase::InitializeViewChange()
    {
        viewChanging = true;
        zoomFocus = FocusState();
        if (zoomFocus == Xaml::FocusState::Unfocused && active) zoomFocus = Xaml::FocusState::Keyboard;
    }

    void ListViewBase::CompleteViewChange()
    {
        viewChanging = false;
        InvalidateMeasure();
    }

    void ListViewBase::MakeVisible(Location const& item)
    {
        if (!item) throw hresult_invalid_argument();
        if (item.Item()) ScrollIntoView(item.Item(), Alignment::Leading);
        else if (auto scroll = viewer.get())
        {
            auto bounds = item.Bounds();
            scroll.ChangeView(double(bounds.X), double(bounds.Y), nullptr, true);
        }
    }

    void ListViewBase::StartViewChangeFrom(Location const& source, Location const& destination)
    {
        if (!source || !destination) throw hresult_invalid_argument();
        if (!source.Item())
        {
            auto index = focusedIndex >= 0 && active ? focusedIndex : first_visible();
            if (index >= 0 && uint32_t(index) < Items().Size()) source.Item(Items().GetAt(index));
        }
        auto value = source.Item();
        if (auto target = location(value))
        {
            auto bounds = node(target).absolute();
            auto origin = absolute();
            bounds.X -= origin.X;
            bounds.Y -= origin.Y;
            source.Bounds(bounds);
        }
        if (destination.Item() || !value) return;
        if (IsZoomedInView())
        {
            auto index = index_of(value);
            auto view = ItemsSource().try_as<Data::ICollectionView>();
            auto groups = view ? view.CollectionGroups() : nullptr;
            if (groups)
            {
                int32_t first{};
                for (auto const& entry : groups)
                {
                    auto group = entry.as<Data::ICollectionViewGroup>();
                    auto count = int32_t(group.GroupItems().Size());
                    if ((index >= first && index - first < count) || mux::runtime::same_item(group.Group(), value))
                    {
                        destination.Item(entry);
                        return;
                    }
                    first += count;
                }
            }
        }
        else if (auto group = value.try_as<Data::ICollectionViewGroup>())
        {
            auto items = group.GroupItems();
            destination.Item(items.Size() ? items.GetAt(0) : group.Group());
            return;
        }
        destination.Item(value);
    }

    void ListViewBase::StartViewChangeTo(Location const&, Location const& destination)
    {
        viewChanging = true;
        if (destination) MakeVisible(destination);
    }

    void ListViewBase::CompleteViewChangeFrom(Location const&, Location const&)
    {
        IsActiveView(false);
        selection_active(false);
    }

    void ListViewBase::CompleteViewChangeTo(Location const&, Location const& destination)
    {
        IsActiveView(true);
        if (!destination) return;
        MakeVisible(destination);
        if (zoomFocus != Xaml::FocusState::Unfocused)
            if (auto target = location(destination.Item())) target.Focus(zoomFocus);
    }
}

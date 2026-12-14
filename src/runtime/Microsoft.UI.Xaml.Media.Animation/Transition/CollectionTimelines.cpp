// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "ThemeTimelines.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation::transitions
{
    using Node = Xaml::implementation::UIElement;
    using Change = winrt::Windows::Foundation::Collections::CollectionChange;
    using Owner = Controls::ItemsControl;

    struct Batch
    {
        weak_ref<Owner> owner;
        Context change;
        ULONGLONG last{};
        event_token tick{};
    };

    // Mutations within a single layout pass are coalesced. Only successive
    // passes count toward the fast-mutation threshold of virtualizing panels.
    static thread_local std::vector<Batch> batches;
    static thread_local std::vector<weak_ref<Element>> reused;
    static thread_local event_token recycleTick{};

    bool is_recycled(Element const& element)
    {
        return std::any_of(reused.begin(), reused.end(), [&](auto const& entry) { return entry.get() == element; });
    }

    static void changed(Owner const& owner, Change change)
    {
        if (!owner || !owner.XamlRoot()) return;
        std::erase_if(batches, [](Batch const& b) { return !b.tick && !b.owner.get(); });
        auto it = std::find_if(batches.begin(), batches.end(), [&](auto const& b) { return b.owner.get() == owner; });
        if (it == batches.end())
        {
            batches.emplace_back().owner = owner;
            it = batches.end() - 1;
        }
        if (!it->tick)
        {
            auto now = GetTickCount64();
            it->change.fast = it->last && now - it->last < 1000 && !!owner.try_as<Controls::ListViewBase>();
            it->last = now;
            it->tick = Media::implementation::CompositionTarget::Rendered([weak = it->owner](auto const&, auto const&)
            {
                auto owner = weak.get();
                for (auto& batch : batches)
                {
                    if (!batch.tick || batch.owner.get() != owner) continue;
                    Media::implementation::CompositionTarget::Rendered(batch.tick);
                    batch.tick = {};
                    batch.change = {};
                }
            });
        }
        auto& value = it->change;
        value.multiple |= value.known();
        value.grid = !!owner.try_as<Controls::GridView>() || !!owner.ItemsPanelRoot().try_as<Controls::ItemsWrapGrid>();
        switch (change)
        {
        case Change::ItemInserted: value.adding = true; break;
        case Change::ItemRemoved: value.deleting = true; break;
        case Change::ItemChanged: value.adding = value.deleting = true; break;
        case Change::Reset: value.reset = true; break;
        }
    }

    Context context(Element const& element)
    {
        if (!element) return {};
        // A control inside the data template is not itself an item. Only
        // actual containers share their owner's layout mutation counters.
        auto parent = Node::node(element).visual_parent();
        if (!parent) return {};
        auto owner = Controls::ItemsControl::GetItemsOwner(parent);
        if (!owner) return {};
        Context value;
        value.provider = !!element.try_as<Controls::ListViewItem>() || !!element.try_as<Controls::GridViewItem>() ||
            !!element.try_as<Controls::ListViewBaseHeaderItem>() || !!element.try_as<Controls::GroupItem>();
        if (batches.empty()) return value;
        for (auto const& batch : batches)
        {
            if (!batch.tick || batch.owner.get() != owner) continue;
            if (!value.provider && owner.IndexFromContainer(element) < 0) break;
            auto result = batch.change;
            result.provider = value.provider;
            // The fallback for ordinary ItemsControl containers applies to
            // collection mutations only. A reset is a content transition.
            if (!result.provider && result.reset) return {};
            return result;
        }
        return value;
    }

    static bool wrap_row(Element const& element, Rect const& start, Rect const& destination, Tracks& outgoing, Tracks& incoming)
    {
        auto parent = Node::node(element).visual_parent();
        if (!parent) return false;
        auto grid = parent.try_as<Controls::ItemsWrapGrid>();
        if (!grid) return false;
        auto clip = parent.Clip();
        auto size = parent.RenderSize();
        bool vertical = grid.Orientation() == Controls::Orientation::Vertical;
        Rect area = clip ? clip.Rect() : Rect{ 0, 0, size.Width, size.Height };
        if (!(area.Width > 0 && area.Height > 0)) return false;

        // Move the old and new copies past opposite edges by equal distances.
        bool forward = vertical ? start.X < destination.X : start.Y < destination.Y;
        float low = vertical ? area.Y : area.X;
        float high = low + (vertical ? area.Height : area.Width);
        float old = vertical ? start.Y : start.X;
        float next = vertical ? destination.Y : destination.X;
        float oldEnd = old + (vertical ? start.Height : start.Width);
        float nextEnd = next + (vertical ? destination.Height : destination.Width);
        float distance = forward ? std::max(high - old, nextEnd - low) : -std::max(oldEnd - low, high - next);
        Point delta{ start.X - destination.X, start.Y - destination.Y };
        Point out = delta, in{};
        if (vertical) { out.Y += distance; in.Y -= distance; }
        else { out.X += distance; in.X -= distance; }
        int a = forward ? TA_ADDTOGRID_ROWOUT : TA_ADDTOGRID_ROWIN;
        int b = forward ? TA_ADDTOGRID_ROWIN : TA_ADDTOGRID_ROWOUT;
        if (!clip)
        {
            outgoing.theme(TAS_ADDTOGRID, b, {}, { delta.X - out.X, delta.Y - out.Y }, true);
            incoming.theme(TAS_ADDTOGRID, a, { -in.X, -in.Y }, {}, true);
        }
        outgoing.theme(TAS_ADDTOGRID, a, delta, out);
        incoming.theme(TAS_ADDTOGRID, b, in, {});
        return true;
    }

    void collection(Context change, Element const& element, Rect const& start, Rect const& destination,
        Trigger trigger, Boards const& boards, Parent& parent)
    {
        parent = trigger == Trigger::Reparent ? Parent::ParentToRoot : Parent::ParentToCommonParent;
        if (element.try_as<Controls::ListViewBaseHeaderItem>()) parent = Parent::ParentToGrandParent;

        Point delta{ start.X - destination.X, start.Y - destination.Y };
        Tracks first(element, destination);
        // The original collection transitions reserve 300 ms for affected
        // items and 220 ms for the disappearing item before closing its gap.
        bool affectedFirst = !change.known() || (change.adding && !change.deleting);
        if (trigger == Trigger::Load)
        {
            auto delay = change.mixed() ? 600 : affectedFirst && !change.reordered ? 300 : 0;
            first.theme(TAS_ADDTOGRID, TA_ADDTOGRID_ADDED, change.reordered ? Point{} : delta, {}, false, delay);
        }
        else if (trigger == Trigger::Unload)
        {
            if (change.reordered) return;
            first.theme(TAS_DELETEFROMGRID, TA_DELETEFROMGRID_DELETED, delta, {}, false, affectedFirst ? 300 : 0);
        }
        else
        {
            auto delay = affectedFirst || change.reordered ? 0 : 220;
            bool sameRow = std::abs(delta.X) < start.Width || std::abs(delta.Y) < start.Height;
            if (change.grid && (change.multiple || !sameRow))
            {
                Tracks second(element, destination);
                if (change.multiple || !wrap_row(element, start, destination, first, second))
                {
                    first.key(x, 0, 0);
                    first.key(y, 0, 0);
                    first.theme(TAS_CROSSFADE, TA_CROSSFADE_INCOMING, {}, {}, false, delay, 0.);
                    second.key(x, delta.X, 0);
                    second.key(y, delta.Y, 0);
                    second.theme(TAS_CROSSFADE, TA_CROSSFADE_OUTGOING, delta, delta, false, delay);
                }
                first.append(boards);
                second.append(boards);
                return;
            }
            if (change.deleting)
                first.theme(TAS_DELETEFROMGRID, TA_DELETEFROMGRID_REMAINING, delta, {}, false, delay);
            else first.theme(TAS_ADDTOGRID, TA_ADDTOGRID_AFFECTED, delta, {}, false, delay);
        }
        first.append(boards);
    }
}

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    void Transition::recycled(Xaml::UIElement const& container)
    {
        if (!container) return;
        if (!transitions::recycleTick)
            transitions::recycleTick = Media::implementation::CompositionTarget::Rendered([](auto const&, auto const&)
            {
                Media::implementation::CompositionTarget::Rendered(transitions::recycleTick);
                transitions::recycleTick = {};
                transitions::reused.clear();
            });
        transitions::reused.emplace_back(container);
    }

    void Transition::items_reordered(Controls::ItemsControl const& owner, uint32_t count)
    {
        // ReplaceAll emits Reset. Restore the more specific operation before
        // this pass is measured so the item copies take the reorder path.
        transitions::changed(owner, transitions::Change::Reset);
        for (auto& batch : transitions::batches)
            if (batch.tick && batch.owner.get() == owner)
            {
                auto& change = batch.change;
                change.reset = change.adding = change.deleting = false;
                change.reordered = true;
                change.multiple = count > 1;
            }
    }

    void Transition::items_changed(Controls::ItemsControl const& owner, transitions::Change change)
    {
        transitions::changed(owner, change);
    }
}

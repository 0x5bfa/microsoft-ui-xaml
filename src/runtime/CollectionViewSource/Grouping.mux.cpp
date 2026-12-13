// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#if __has_include("Data.SortDescription.g.h")
#include "runtime/GroupDescription/GroupDescription.mux.h"
#include "Shaping.h"
#include <unordered_map>
#include <unordered_set>

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    namespace
    {
        Order ids(Ordered const& items)
        {
            Order result;
            result.reserve(items.size());
            for (auto row : items) result.push_back(row->id);
            return result;
        }

        Values values(Ordered const& items)
        {
            Values result;
            result.reserve(items.size());
            for (auto row : items) result.push_back(row->item.get());
            return result;
        }

        // Items in the longest increasing subsequence of the old positions
        // stay put. Everything else is a removal, an insertion or both.
        struct Delta
        {
            std::vector<uint32_t> removed, inserted;
            std::optional<uint32_t> changed;

            Delta(Order const& old, Order const& next, uint64_t replacement)
            {
                std::unordered_map<uint64_t, uint32_t> positions;
                for (uint32_t i = 0; i < old.size(); ++i) positions.emplace(old[i], i);
                std::vector<uint32_t> tails, ends, previous(next.size(), UINT32_MAX);
                for (uint32_t i = 0; i < next.size(); ++i)
                {
                    auto entry = positions.find(next[i]);
                    if (entry == positions.end()) continue;
                    auto index = entry->second;
                    if (next[i] == replacement)
                    {
                        if (i != index) continue;
                        changed = i;
                    }
                    auto it = std::lower_bound(tails.begin(), tails.end(), index);
                    auto length = size_t(it - tails.begin());
                    if (length) previous[i] = ends[length - 1];
                    if (it == tails.end()) { tails.push_back(index); ends.push_back(i); }
                    else { *it = index; ends[length] = i; }
                }
                std::vector<bool> keepOld(old.size()), keepNext(next.size());
                for (auto i = ends.empty() ? UINT32_MAX : ends.back(); i != UINT32_MAX; i = previous[i])
                {
                    keepOld[positions.at(next[i])] = true;
                    keepNext[i] = true;
                }
                for (auto i = uint32_t(old.size()); i > 0; --i)
                    if (!keepOld[i - 1]) removed.push_back(i - 1);
                for (uint32_t i = 0; i < next.size(); ++i)
                    if (!keepNext[i]) inserted.push_back(i);
            }

            void publish(ViewList<Value>& list, Values const& next, Failure& failure) const
            {
                for (auto i : removed) failure.attempt([&] { list.edit(Change::ItemRemoved, i); });
                for (auto i : inserted) failure.attempt([&] { list.edit(Change::ItemInserted, i, next[i]); });
                if (changed) failure.attempt([&] { list.edit(Change::ItemChanged, *changed, next[*changed]); });
            }
        };

        // Build the group tree off to the side. No observable list changes
        // until all application comparers, selectors and converters succeed.
        struct Branch
        {
            using Children = std::vector<std::shared_ptr<Branch>>;
            Node node{ nullptr };
            Value entry{ nullptr };
            Value name{ nullptr };
            Children children;
            Ordered leaves;
            uint32_t oldPosition{ UINT32_MAX };

            GroupNode* data() const { return get_self<GroupNode>(node); }

            void seed(Rules const& rule, size_t depth)
            {
                if (depth == rule.groups.size()) return;
                for (auto const& key : snapshot(rule.groups[depth].GroupNames()))
                    create(rule, depth, key);
            }

            Branch& create(Rules const& rule, size_t depth, Value const& key)
            {
                auto child = std::make_shared<Branch>();
                child->name = key;
                child->node = make<GroupNode>(key, true, depth + 1 == rule.groups.size());
                child->entry = child->node;
                child->seed(rule, depth + 1);
                auto custom = rule.groups[depth].CustomSort();
                auto at = children.end();
                if (custom)
                    at = std::find_if(children.begin(), children.end(), [&](auto const& other)
                    {
                        return custom(child->node, other->node) < 0;
                    });
                children.insert(at, child);
                return *child;
            }

            void add(Rules const& rule, size_t depth, Row* row)
            {
                if (depth == rule.groups.size())
                {
                    leaves.push_back(row);
                    return;
                }
                auto const& description = rule.groups[depth];
                for (auto const& key : row->names.at(depth))
                {
                    auto value = key->get();
                    auto found = std::find_if(children.begin(), children.end(), [&](auto const& child)
                    {
                        return description.NamesMatch(child->name, value);
                    });
                    auto& child = found == children.end() ? create(rule, depth, value) : **found;
                    child.add(rule, depth + 1, row);
                    // A group CustomSort compares a new empty group against
                    // the counts accumulated so far, including upper levels.
                    child.data()->load(row->item.get());
                }
            }

            void arrange(Rules const& rule, size_t depth, Items const& previous)
            {
                if (depth == rule.groups.size()) return;
                auto const& description = rule.groups[depth];
                auto old = snapshot(previous);
                std::vector<bool> claimed(old.size());
                for (auto const& child : children)
                {
                    Items oldChildren{ nullptr };
                    for (uint32_t i = 0; i < old.size(); ++i)
                    {
                        if (claimed[i]) continue;
                        auto node = old[i].as<Node>();
                        if (!depth) node = node.Group().as<Node>();
                        auto existing = get_self<GroupNode>(node);
                        if (!description.NamesMatch(existing->key.get(), child->name)) continue;
                        claimed[i] = true;
                        child->oldPosition = i;
                        oldChildren = existing->children.get();
                        break;
                    }
                    child->arrange(rule, depth + 1, oldChildren);
                    child->data()->assign(values(child->leaves));
                }

                SortOrder sort(description.SortDescriptions(), description.CustomSort(), rule.sort.culture);
                if (!sort.fields.empty())
                {
                    std::map<Branch*, SortKeys> keys;
                    for (auto const& child : children) keys.emplace(child.get(), sort.keys(child->node));
                    stable_order(children, [&](auto const& a, auto const& b)
                    {
                        return sort.compare(a->node, keys.at(a.get()), b->node, keys.at(b.get())) < 0;
                    });
                }
                else if (previous && !sort.custom)
                {
                    // Retain the relative order of surviving groups. Newly
                    // encountered names take their first sorted item's place.
                    Children existing;
                    for (auto const& child : children)
                        if (child->oldPosition != UINT32_MAX) existing.push_back(child);
                    std::sort(existing.begin(), existing.end(), [](auto const& a, auto const& b)
                    {
                        return a->oldPosition < b->oldPosition;
                    });
                    auto next = existing.begin();
                    for (auto& child : children) if (child->oldPosition != UINT32_MAX) child = *next++;
                }

                for (auto const& child : children)
                {
                    leaves.insert(leaves.end(), child->leaves.begin(), child->leaves.end());
                    if (child->oldPosition != UINT32_MAX)
                    {
                        child->entry = old[child->oldPosition];
                        child->node = child->entry.as<Node>();
                        if (!depth) child->node = child->node.Group().as<Node>();
                    }
                    else if (!depth)
                    {
                        auto wrapper = make_self<GroupNode>(child->node, false, true);
                        wrapper->wrapper = true;
                        child->entry = wrapper.as<Node>();
                    }
                }
            }

            void publish(Items const& list, bool reset, Failure& failure, uint64_t replacement)
            {
                Order old, next;
                Values entries;
                auto identity = [](Value const& value) { return uint64_t(reinterpret_cast<uintptr_t>(get_abi(value.as<Node>()))); };
                auto previous = snapshot(list);
                for (auto const& item : previous) old.push_back(identity(item));
                for (auto const& child : children)
                {
                    auto group = child->data();
                    bool fresh = child->oldPosition == UINT32_MAX;
                    if (auto subgroups = group->children.get())
                        child->publish(subgroups, fresh, failure, replacement);
                    auto current = ids(child->leaves);
                    bool countChanged = current.size() != group->order.size();
                    if (!fresh)
                    {
                        Delta(group->order, current, replacement).publish(*group, values(child->leaves), failure);
                        if (countChanged) failure.attempt([&] { group->count_changed(); });
                    }
                    group->order = std::move(current);
                    next.push_back(identity(child->entry));
                    entries.push_back(child->entry);
                }
                auto target = get_self<ViewList<Value>>(list);
                if (reset) target->assign(entries);
                else
                {
                    auto delta = Delta(old, next, 0);
                    for (auto i : delta.removed)
                    {
                        if (std::find(next.begin(), next.end(), old[i]) != next.end()) continue;
                        auto node = previous[i].as<Node>();
                        auto group = get_self<GroupNode>(node);
                        if (group->wrapper) group = get_self<GroupNode>(node.Group().as<Node>());
                        while (group->Size()) failure.attempt([&] { group->edit(Change::ItemRemoved, group->Size() - 1); });
                        group->order.clear();
                        failure.attempt([&] { group->count_changed(); });
                    }
                    delta.publish(*target, entries, failure);
                }
            }
        };
    }

    void ShapedView::synchronize(Ordered const& leaves, Failure& failure, uint64_t replacement)
    {
        auto next = ids(leaves);
        auto delta = Delta(order, next, replacement);
        auto old = currency();
        uint64_t currentId = old.index >= 0 && size_t(old.index) < order.size() ? order[old.index] : 0;
        auto found = currentId ? std::find(next.begin(), next.end(), currentId) : next.end();
        bool preserve = found != next.end() && currentId != replacement;
        bool wasEmpty = order.empty();
        for (auto i : delta.removed)
        {
            edit_items(Change::ItemRemoved, i);
            failure.attempt([&] { notify(Change::ItemRemoved, i); });
        }
        for (auto i : delta.inserted)
        {
            edit_items(Change::ItemInserted, i, leaves[i]->item.get());
            failure.attempt([&] { notify(Change::ItemInserted, i); });
        }
        if (delta.changed)
        {
            auto i = *delta.changed;
            edit_items(Change::ItemChanged, i, leaves[i]->item.get());
            failure.attempt([&] { notify(Change::ItemChanged, i); });
        }
        auto index = found != next.end() ? int32_t(found - next.begin()) :
            old.before || wasEmpty ? -1 : old.after ? int32_t(next.size()) : std::min(old.index, int32_t(next.size()) - 1);
        order.swap(next);
        bool move = currentId && !preserve;
        if (move) failure.attempt([&] { begin_move(false); });
        if (move || index != position)
        {
            place(index);
            failure.attempt([&] { publish(old, move); });
        }
    }

    void ShapedView::apply(Ordered const& accepted, Rules const& rule, bool reset, bool liveOnly, uint64_t replacement)
    {
        bool grouping = !rule.groups.empty();
        bool switchGroups = grouping != grouped;
        auto list = groups.get();
        if (grouping && !list) groups.set(list = make<ViewList<Value>>());
        Branch root;
        if (grouping)
        {
            root.seed(rule, 0);
            for (auto row : accepted)
            {
                for (auto const& names : row->names) if (names.size() != 1) reset = true;
                root.add(rule, 0, row);
            }
            root.arrange(rule, 0, reset ? nullptr : list);
        }
        auto const& leaves = grouping ? root.leaves : accepted;
        auto next = ids(leaves);
        if (liveOnly && !switchGroups && leaves.size() == output.size())
        {
            bool same = true;
            for (size_t i = 0; i < leaves.size() && same; ++i)
                same = mux::runtime::same_item(output[i]->get(), leaves[i]->item.get());
            if (same && !grouping)
            {
                order.swap(next);
                return;
            }
        }
        if (!reset && restoring)
        {
            auto changes = Delta(order, next, 0);
            double cost = double(changes.removed.size() + changes.inserted.size()) * (double(leaves.size()) * 14 + 30000);
            reset = cost > std::max(50000000.0, 2 * double(leaves.size()) * (grouping ? 13000 : 1400));
        }
        Failure failure;
        if (!reset)
        {
            if (grouping) root.publish(list, false, failure, replacement);
            synchronize(leaves, failure, replacement);
            failure.check();
            return;
        }

        auto old = currency();
        failure.attempt([&] { begin_move(false); });
        reset_items(values(leaves));
        order.swap(next);
        direct = false;
        grouped = grouping;
        int32_t target = -1;
        if (!leaves.empty() && !old.before)
        {
            uint32_t index{};
            target = old.after ? int32_t(leaves.size()) : IndexOf(old.item, index) ? int32_t(index) : 0;
        }
        place(target);
        if (grouping)
        {
            root.publish(list, true, failure, replacement);
            if (!switchGroups) failure.attempt([&] { get_self<ViewList<Value>>(list)->notify(Change::Reset, 0); });
        }
        if (switchGroups) failure.attempt([&] { property(L"CollectionGroups"); });
        failure.attempt([&] { notify(Change::Reset, 0); });
        if (switchGroups && !grouping)
        {
            auto previous = get_self<ViewList<Value>>(list);
            previous->assign({});
            failure.attempt([&] { previous->notify(Change::Reset, 0); });
        }
        // A selection cleared by a synchronized Selector is restored. An
        // explicit move to another item in the Reset handler is respected.
        if (before && target >= 0)
        {
            old = currency();
            failure.attempt([&] { begin_move(false); });
            place(target);
        }
        failure.attempt([&] { publish(old, true); });
        failure.check();
    }
}
#endif

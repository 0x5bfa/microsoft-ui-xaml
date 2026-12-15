// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ViewList.h"
#include "CollectionMoveView.h"
#include "CollectionRangeChangeView.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.mux.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    // INCC describes the final state of a range edit. IObservableVector
    // exposes each step separately. Keep only a map to the updated source
    // and the old payload for the duration of that notification.
    struct ChangeProjection
    {
        using Callback = std::function<void(Change, uint32_t)>;
        using Action = Interop::NotifyCollectionChangedAction;
        using Bindable = Interop::IBindableVector;
        bool active() const { return move || range; }
        uint32_t size() const { return move ? move->GetSize() : range->GetSize(); }

        Value at(uint32_t index) const
        {
            if (index >= size()) throw hresult_out_of_bounds();
            if (move) return source_at(move->GetSourceIndex(index));
            auto location = range->GetLocation(index);
            return location.isOldItem ? oldItems.GetAt(location.index) : source_at(location.index);
        }

        bool index_of(Value const& value, uint32_t& index) const
        {
            if (range)
            {
                uint32_t sourceIndex{}, oldIndex{};
                auto found = source ? source.IndexOf(value, sourceIndex) : vector.IndexOf(value, sourceIndex);
                auto oldFound = oldItems && oldItems.IndexOf(value, oldIndex);
                using Result = CollectionRangeChangeView::IndexOfResult;
                auto result = range->ResolveIndexOf(found, sourceIndex, oldFound, oldIndex, &index);
                if (result != Result::Ambiguous) return result == Result::Found;
            }
            for (index = 0; index < size(); ++index) if (mux::runtime::same_item(at(index), value)) return true;
            index = 0;
            return false;
        }

        void change(Value const& sender, Interop::NotifyCollectionChangedEventArgs const& args, Callback const& callback)
        {
            if (preparing || active()) { nested = true; return; }
            auto action = args ? args.Action() : Action::Reset;
            if (action == Action::Reset || (action == Action::Move && !project_moves()))
            {
                callback(Change::Reset, 0);
                return;
            }

            Failure failure;
            std::optional<Change> single;
            uint32_t index{};
            preparing = true;
            failure.attempt([&]
            {
                auto oldIndex = action == Action::Remove || action == Action::Move ? args.OldStartingIndex() : 0;
                auto newIndex = action == Action::Remove ? 0 : args.NewStartingIndex();
                int32_t start = action == Action::Remove ? oldIndex : newIndex;
                if (start < 0 && action != Action::Move) { nested = true; return; }
                index = uint32_t(start);
                if (action != Action::Add) oldItems = args.OldItems();
                Bindable added{ nullptr };
                if (action != Action::Remove) added = args.NewItems();
                auto removedCount = oldItems ? oldItems.Size() : 0;
                auto addedCount = added ? added.Size() : 0;
                if (action == Action::Add && (!added || addedCount == 1)) single = Change::ItemInserted;
                else if (action == Action::Remove && (!oldItems || removedCount == 1)) single = Change::ItemRemoved;
                else if (action == Action::Replace && (!added || !oldItems || (removedCount == 1 && addedCount == 1)))
                    single = Change::ItemChanged;
                if (single) return;
                source = sender.try_as<Bindable>();
                if (!source) vector = sender.try_as<wc::IVector<Value>>();
                if (!source && !vector) { nested = true; return; }
                auto count = source ? source.Size() : vector.Size();
                if (action == Action::Move)
                {
                    if (!CollectionMoveView::HasValidArguments(oldIndex, newIndex, removedCount, addedCount) ||
                        (!nested && !CollectionMoveView::IsValid(count, oldIndex, newIndex, removedCount, addedCount)))
                        throw hresult_invalid_argument(L"Invalid collection move.");
                    if (nested || oldIndex == newIndex) return;
                    move.emplace(count, uint32_t(oldIndex), index, removedCount);
                    for (uint32_t i = 0; i < removedCount && !nested; ++i)
                    {
                        move->RemoveNext();
                        callback(Change::ItemRemoved, uint32_t(oldIndex));
                    }
                    for (uint32_t i = 0; i < addedCount && !nested; ++i)
                    {
                        move->InsertNext();
                        callback(Change::ItemInserted, index + i);
                    }
                    return;
                }
                if (!CollectionRangeChangeView::IsValid(count, start, removedCount, addedCount))
                {
                    nested = true;
                    return;
                }
                range.emplace(count, index, removedCount, addedCount);
                auto replaced = std::min(removedCount, addedCount);
                for (uint32_t i = 0; i < replaced && !nested; ++i)
                {
                    range->ReplaceNext();
                    callback(Change::ItemChanged, index + i);
                }
                for (uint32_t i = replaced; i < removedCount && !nested; ++i)
                {
                    range->RemoveNext();
                    callback(Change::ItemRemoved, index + replaced);
                }
                for (uint32_t i = replaced; i < addedCount && !nested; ++i)
                {
                    range->InsertNext();
                    callback(Change::ItemInserted, index + i);
                }
            });
            move.reset();
            range.reset();
            oldItems = nullptr;
            source = nullptr;
            vector = nullptr;
            preparing = false;
            if (std::exchange(nested, false) || failure.error)
                failure.attempt([&] { callback(Change::Reset, 0); });
            else if (single) callback(*single, index);
            failure.check();
        }

    private:
        Value source_at(uint32_t index) const
        {
            return source ? source.GetAt(index) : vector.GetAt(index);
        }
        static bool project_moves()
        {
            return Settings::implementation::XamlOptionalChanges::IsChangeEnabled(Settings::XamlChangeId::CollectionMoveNotifications);
        }
        bool preparing{}, nested{};
        std::optional<CollectionMoveView> move;
        std::optional<CollectionRangeChangeView> range;
        Bindable source{ nullptr }, oldItems{ nullptr };
        wc::IVector<Value> vector{ nullptr };
    };
}

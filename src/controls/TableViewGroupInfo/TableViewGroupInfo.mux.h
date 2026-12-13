// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupInfo.g.h"
#include "controls/ItemsControl/ItemValues.h"
#include "runtime/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupInfo : mux::runtime::Tracked<TableViewGroupInfo, TableViewGroupInfoT<TableViewGroupInfo, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewGroupInfo(IInspectable const& key, IInspectable const& group, int32_t count, bool expanded)
            : count(count), expanded(expanded)
        {
            m_key.set(key);
            m_group.set(group);
        }
        IInspectable Key() { return m_key.get(); }
        IInspectable Group() { return m_group.get(); }
        int32_t Level() { return 0; }
        int32_t ItemCount() { return count; }
        bool IsExpanded() { return expanded; }
        bool IsExpandable() { return count > 0; }
        hstring KeyText() { return mux::runtime::item_text(Key()); }
        hstring ItemCountText() { return to_hstring(count); }
        event_token PropertyChanged(Data::PropertyChangedEventHandler const& handler) { return changes.add(handler); }
        void PropertyChanged(event_token const& token) noexcept { changes.remove(token); }
        void update(bool value)
        {
            if (std::exchange(expanded, value) != value)
                changes.notify(get_strong().as<Tabular::TableViewGroupInfo>(), Data::PropertyChangedEventArgs(L"IsExpanded"));
        }
    private:
        int32_t count;
        bool expanded;
        mux::runtime::tracker_ref<IInspectable> m_key{ tracking }, m_group{ tracking };
        mux::runtime::CollectionEvent<Data::PropertyChangedEventHandler> changes{ tracking };
    };
}

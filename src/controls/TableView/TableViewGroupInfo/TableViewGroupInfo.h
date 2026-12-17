// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupInfo.g.h"
#include "controls/ItemsControl/ItemValues.h"
#include "framework/Collections/CollectionEvent.h"
#include "framework/ResourceLoader/strings/TabularStrings.h"
#include <winrt/Windows.Globalization.NumberFormatting.h>

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupInfo : mux::runtime::Tracked<TableViewGroupInfo, TableViewGroupInfoT<TableViewGroupInfo, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewGroupInfo(IInspectable const& key, IInspectable const& group, int32_t count, bool expanded);
        IInspectable Key();
        IInspectable Group();
        int32_t Level();
        int32_t ItemCount();
        bool IsExpanded();
        bool IsExpandable();
        hstring KeyText();

        hstring ItemCountText();

        event_token PropertyChanged(Data::PropertyChangedEventHandler const& handler);
        void PropertyChanged(event_token const& token) noexcept;
        void update(bool value);
    private:
        int32_t count;
        bool expanded;
        mux::runtime::tracker_ref<IInspectable> m_key{ tracking }, m_group{ tracking };
        mux::runtime::CollectionEvent<Data::PropertyChangedEventHandler> changes{ tracking };
    };
}

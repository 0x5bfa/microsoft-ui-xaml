// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupInfo.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"
#include "runtime/Microsoft.UI.Xaml/Resources/TabularStrings.h"
#include <winrt/Windows.Globalization.NumberFormatting.h>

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
        hstring KeyText()
        {
            auto key = Key();
            if (!key) return mux::runtime::tabular_string(L"TableViewGroupHeaderNull", L"(null)");
            if (auto value = key.try_as<bool>())
                return *value ? mux::runtime::tabular_string(L"TableViewBooleanTrue", L"True") :
                    mux::runtime::tabular_string(L"TableViewBooleanFalse", L"False");
            if (key.try_as<winrt::Windows::Foundation::IPropertyValue>() ||
                key.try_as<winrt::Windows::Foundation::IStringable>() || key.try_as<Data::ICustomPropertyProvider>())
                return mux::runtime::item_text(key);
            return mux::runtime::tabular_string(L"TableViewGroupHeaderFallback", L"(group)");
        }

        hstring ItemCountText()
        {
            auto number = to_hstring(count);
            try
            {
                winrt::Windows::Globalization::NumberFormatting::DecimalFormatter formatter;
                formatter.IntegerDigits(1);
                formatter.FractionDigits(0);
                number = formatter.FormatInt(count);
            }
            catch (hresult_error const& error)
            {
                if (error.code() == E_OUTOFMEMORY) throw;
            }
            std::wstring text{ mux::runtime::tabular_string(L"TableViewGroupHeaderCountFormat", L"({0})") };
            if (auto index = text.find(L"{0}"); index != text.npos) text.replace(index, 3, number.c_str());
            else text.append(number.c_str());
            return hstring(text);
        }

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

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Tabular.TableViewGroupInfo.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewGroupInfo::TableViewGroupInfo(IInspectable const& key, IInspectable const& group, int32_t count, bool expanded) : count(count), expanded(expanded)
        {
            m_key.set(key);
            m_group.set(group);
        }

    winrt::Windows::Foundation::IInspectable TableViewGroupInfo::Key() { return m_key.get(); }

    winrt::Windows::Foundation::IInspectable TableViewGroupInfo::Group() { return m_group.get(); }

    int32_t TableViewGroupInfo::Level() { return 0; }

    int32_t TableViewGroupInfo::ItemCount() { return count; }

    bool TableViewGroupInfo::IsExpanded() { return expanded; }

    bool TableViewGroupInfo::IsExpandable() { return count > 0; }

    hstring TableViewGroupInfo::KeyText()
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

    hstring TableViewGroupInfo::ItemCountText()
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

    event_token TableViewGroupInfo::PropertyChanged(Data::PropertyChangedEventHandler const& handler) { return changes.add(handler); }

    void TableViewGroupInfo::PropertyChanged(event_token const& token) noexcept { changes.remove(token); }

    void TableViewGroupInfo::update(bool value)
    {
            if (std::exchange(expanded, value) != value)
                changes.notify(get_strong().as<Tabular::TableViewGroupInfo>(), Data::PropertyChangedEventArgs(L"IsExpanded"));
        }
}

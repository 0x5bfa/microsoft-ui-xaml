// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Tabular.TableViewGroupCollapsedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewGroupCollapsedEventArgs::TableViewGroupCollapsedEventArgs(IInspectable const& key, IInspectable const& group)
    {
            m_key.set(key);
            m_group.set(group);
        }

    winrt::Windows::Foundation::IInspectable TableViewGroupCollapsedEventArgs::GroupKey() { return m_key.get(); }

    winrt::Windows::Foundation::IInspectable TableViewGroupCollapsedEventArgs::Group() { return m_group.get(); }
}

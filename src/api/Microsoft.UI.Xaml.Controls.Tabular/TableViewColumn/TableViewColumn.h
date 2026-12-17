// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewColumn.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewColumn : generated::TableViewColumnT<TableViewColumn>
    {
        static Xaml::GridLength DefaultWidth() { return { 120, Xaml::GridUnitType::Pixel }; }
        Data::Binding DisplayMemberBinding() { return display.get(); }
        void DisplayMemberBinding(Data::Binding const& value);
        Data::Binding CellToolTipBinding() { return tip.get(); }
        void CellToolTipBinding(Data::Binding const& value);
        Tabular::ITableViewSortComparer CustomSortComparer() { return comparer.get(); }
        void CustomSortComparer(Tabular::ITableViewSortComparer const& value)
        {
            if (value == comparer.get()) return;
            comparer.set(value);
            NotifyCellContentChanged();
        }
        virtual hstring GetSortMemberPathCore();
        virtual Xaml::FrameworkElement GenerateElementCore(Object const&);
        void NotifyCellContentChanged();
        void changed(Property const&) override;
        void set_width(double value);
        std::function<void()> refresh;
        weak_ref<Tabular::TableView> table;
    private:
        mux::runtime::tracker_ref<Tabular::ITableViewSortComparer> comparer{ tracking };
        mux::runtime::tracker_ref<Data::Binding> display{ tracking }, tip{ tracking };
    };
}

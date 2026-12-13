// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewRowTemplateSelector.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewRowTemplateSelector : generated::TableViewRowTemplateSelectorT<TableViewRowTemplateSelector>
    {
        Xaml::DataTemplate SelectTemplateCore(IInspectable const& item) override;
        Xaml::DataTemplate SelectTemplateCore(IInspectable const& item, Xaml::DependencyObject const&) override
        {
            return SelectTemplateCore(item);
        }
        weak_ref<Tabular::TableView> table;
    };
}

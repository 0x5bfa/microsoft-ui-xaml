// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewTemplateColumn.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewTemplateColumn : generated::TableViewTemplateColumnT<TableViewTemplateColumn>
    {
        Xaml::FrameworkElement GenerateElementCore(Object const&) override;
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COLUMNS)
    Xaml::FrameworkElement TableViewTemplateColumn::GenerateElementCore(Object const& data)
    {
        if (auto templateValue = CellTemplate())
            return templateValue.LoadContent().try_as<Xaml::FrameworkElement>();
        return TableViewColumn::GenerateElementCore(data);
    }
#else
#include "Controls.Tabular.TableViewTemplateColumn.factory.g.inl"
#endif

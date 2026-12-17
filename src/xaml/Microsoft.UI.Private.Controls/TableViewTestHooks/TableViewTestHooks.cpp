// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEREORDER)
    bool TableViewTestHooks::BeginColumnReorderDrag(Object const& object, Object const& column)
    {
        auto table = table_from(object);
        return table && table->begin_reorder(column.try_as<grid::TableViewColumn>());
    }

    bool TableViewTestHooks::UpdateColumnReorderDrag(Object const& object, double translation)
    {
        auto table = table_from(object);
        return table && table->reorder(translation, false);
    }

    bool TableViewTestHooks::CompleteColumnReorderDrag(Object const& object, double translation)
    {
        auto table = table_from(object);
        return table && table->reorder(translation, true);
    }

    bool TableViewTestHooks::IsColumnReorderDragging(Object const& object)
    {
        auto table = table_from(object);
        return table && table->dragged.get();
    }
#else
#include "Microsoft.UI.Private.Controls.TableViewTestHooks.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    event_token TableViewTestHooks::RowCellRebuilt(Handler const& handler) { return rebuilt.add(handler); }

    void TableViewTestHooks::RowCellRebuilt(event_token const& token) { rebuilt.remove(token); }

    void TableViewTestHooks::notify(Object const& row) { rebuilt(row, nullptr); }
}
#endif

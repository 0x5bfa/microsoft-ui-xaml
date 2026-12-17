// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.TableViewTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct TableViewTestHooks : TableViewTestHooksT<TableViewTestHooks>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        using Handler = winrt::Windows::Foundation::EventHandler<Object>;
        static bool BeginColumnReorderDrag(Object const&, Object const&);
        static bool UpdateColumnReorderDrag(Object const&, double);
        static bool CompleteColumnReorderDrag(Object const&, double);
        static bool IsColumnReorderDragging(Object const&);
        static event_token RowCellRebuilt(Handler const& handler) { return rebuilt.add(handler); }
        static void RowCellRebuilt(event_token const& token) { rebuilt.remove(token); }
        static void notify(Object const& row) { rebuilt(row, nullptr); }
    private:
        inline static event<Handler> rebuilt;
    };
}

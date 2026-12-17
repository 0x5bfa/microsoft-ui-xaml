// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListViewPersistenceHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListViewPersistenceHelper : ListViewPersistenceHelperT<ListViewPersistenceHelper>
    {
        static hstring GetRelativeScrollPosition(Controls::ListViewBase const&, Controls::ListViewItemToKeyHandler const&);
        static winrt::Windows::Foundation::IAsyncAction SetRelativeScrollPositionAsync(
            Controls::ListViewBase, hstring, Controls::ListViewKeyToItemHandler);
    };
}

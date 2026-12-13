// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ItemsViewTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ItemsViewTestHooks : ItemsViewTestHooksT<ItemsViewTestHooks>
    {
        using View = Xaml::Controls::ItemsView;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<View, winrt::Windows::Foundation::IInspectable>;
        static event_token KeyboardNavigationReferenceOffsetChanged(Handler const& handler) { return changed.add(handler); }
        static void KeyboardNavigationReferenceOffsetChanged(event_token const& token) noexcept { changed.remove(token); }
        static winrt::Windows::Foundation::Point GetKeyboardNavigationReferenceOffset(View const&);
        static Xaml::Controls::ScrollView GetScrollViewPart(View const& view) { return view ? view.ScrollView() : nullptr; }
        static Xaml::Controls::ItemsRepeater GetItemsRepeaterPart(View const&);
        static Xaml::Controls::SelectionModel GetSelectionModel(View const&);
        static void notify(View const& view) { changed(view, nullptr); }
    private:
        inline static event<Handler> changed;
    };
}

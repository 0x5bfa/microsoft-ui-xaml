// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMSVIEWNAVIGATION)
    winrt::Windows::Foundation::Point ItemsViewTestHooks::GetKeyboardNavigationReferenceOffset(View const& view)
    {
        return view ? get_self<Xaml::Controls::implementation::ItemsView>(view)->reference() :
            winrt::Windows::Foundation::Point{ -1, -1 };
    }

    Xaml::Controls::ItemsRepeater ItemsViewTestHooks::GetItemsRepeaterPart(View const& view)
    {
        return view ? get_self<Xaml::Controls::implementation::ItemsView>(view)->repeater() : nullptr;
    }

    Xaml::Controls::SelectionModel ItemsViewTestHooks::GetSelectionModel(View const& view)
    {
        return view ? get_self<Xaml::Controls::implementation::ItemsView>(view)->model() : nullptr;
    }
#else
#include "Microsoft.UI.Private.Controls.ItemsViewTestHooks.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    event_token ItemsViewTestHooks::KeyboardNavigationReferenceOffsetChanged(Handler const& handler) { return changed.add(handler); }

    void ItemsViewTestHooks::KeyboardNavigationReferenceOffsetChanged(event_token const& token) noexcept { changed.remove(token); }

    Xaml::Controls::ScrollView ItemsViewTestHooks::GetScrollViewPart(View const& view) { return view ? view.ScrollView() : nullptr; }

    void ItemsViewTestHooks::notify(View const& view) { changed(view, nullptr); }
}
#endif

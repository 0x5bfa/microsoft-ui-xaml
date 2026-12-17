// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ScrollViewTestHooks.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ScrollViewTestHooks::Flag ScrollViewTestHooks::GetAutoHideScrollControllers(Xaml::Controls::ScrollView const& view)
    {
            return view ? get_self<Xaml::Controls::implementation::ScrollView>(view)->autoHide : nullptr;
        }

    void ScrollViewTestHooks::SetAutoHideScrollControllers(Xaml::Controls::ScrollView const& view, Flag const& value)
    {
            if (view)
            {
                auto control = get_self<Xaml::Controls::implementation::ScrollView>(view);
                control->autoHide = value;
                control->update_state(false);
            }
        }
}

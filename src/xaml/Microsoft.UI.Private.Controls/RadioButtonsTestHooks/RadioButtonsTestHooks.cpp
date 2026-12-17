// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_RADIOBUTTONS)
    void RadioButtonsTestHooks::SetTestHooksEnabled(Group const& group, bool enabled)
    {
        if (group) get_self<RadioGroup>(group)->enable_test_hooks(enabled);
    }

    int32_t RadioButtonsTestHooks::GetRows(Group const& group)
    {
        return group ? get_self<RadioGroup>(group)->metrics().rows : -1;
    }

    int32_t RadioButtonsTestHooks::GetColumns(Group const& group)
    {
        return group ? get_self<RadioGroup>(group)->metrics().columns : -1;
    }

    int32_t RadioButtonsTestHooks::GetLargerColumns(Group const& group)
    {
        return group ? get_self<RadioGroup>(group)->metrics().larger : -1;
    }
#else
#include "Microsoft.UI.Private.Controls.RadioButtonsTestHooks.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    event_token RadioButtonsTestHooks::LayoutChanged(Handler const& handler) { return changed.add(handler); }

    void RadioButtonsTestHooks::LayoutChanged(event_token const& token) noexcept { changed.remove(token); }

    void RadioButtonsTestHooks::notify(Group const& group) { changed(group, nullptr); }
}
#endif

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.RadioButtonsTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct RadioButtonsTestHooks : RadioButtonsTestHooksT<RadioButtonsTestHooks>
    {
        using Group = Xaml::Controls::RadioButtons;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Group, winrt::Windows::Foundation::IInspectable>;
        static void SetTestHooksEnabled(Group const&, bool);
        static int32_t GetRows(Group const&);
        static int32_t GetColumns(Group const&);
        static int32_t GetLargerColumns(Group const&);
        static event_token LayoutChanged(Handler const& handler) { return changed.add(handler); }
        static void LayoutChanged(event_token const& token) noexcept { changed.remove(token); }
        static void notify(Group const& group) { changed(group, nullptr); }

    private:
        inline static event<Handler> changed;
    };
}

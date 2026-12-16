// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.MUXControlsTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct MUXControlsTestHooks : MUXControlsTestHooksT<MUXControlsTestHooks>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        using Args = Controls::MUXControlsTestHooksLoggingMessageEventArgs;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Object, Args>;

        static void SetOutputDebugStringLevelForType(hstring const& type, bool info, bool verbose);
        static void SetLoggingLevelForType(hstring const& type, bool info, bool verbose);
        static void SetLoggingLevelForInstance(Object const& sender, bool info, bool verbose);
        static event_token LoggingMessage(Handler const& handler) { return messages.add(handler); }
        static void LoggingMessage(event_token const& token) noexcept { messages.remove(token); }

        inline static event<Handler> messages;
    };
}

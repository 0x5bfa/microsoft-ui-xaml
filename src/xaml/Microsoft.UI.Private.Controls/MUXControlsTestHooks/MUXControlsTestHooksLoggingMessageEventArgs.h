// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.MUXControlsTestHooksLoggingMessageEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct MUXControlsTestHooksLoggingMessageEventArgs : MUXControlsTestHooksLoggingMessageEventArgsT<MUXControlsTestHooksLoggingMessageEventArgs>
    {
        MUXControlsTestHooksLoggingMessageEventArgs(hstring const& message, bool verbose);
        hstring Message() const { return m_message; }
        bool IsVerboseLevel() const { return m_verbose; }

    private:
        hstring m_message;
        bool m_verbose;
    };
}

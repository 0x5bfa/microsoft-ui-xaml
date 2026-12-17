// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "MUXControlsTestHooksLoggingMessageEventArgs.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    MUXControlsTestHooksLoggingMessageEventArgs::MUXControlsTestHooksLoggingMessageEventArgs(hstring const& message, bool verbose) :
        m_message(message), m_verbose(verbose)
    {
    }

    hstring MUXControlsTestHooksLoggingMessageEventArgs::Message() const { return m_message; }

    bool MUXControlsTestHooksLoggingMessageEventArgs::IsVerboseLevel() const { return m_verbose; }
}

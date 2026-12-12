// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <Indexes.g.h>

class CDependencyObject;

namespace DirectUI
{
    bool RaiseClipboardCopyEvent(CDependencyObject& sender, KnownEventIndex event);
    bool RaiseClipboardCutEvent(CDependencyObject& sender, KnownEventIndex event);
    bool RaiseClipboardPasteEvent(CDependencyObject& sender, KnownEventIndex event);
}

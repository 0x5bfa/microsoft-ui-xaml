// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CCoreServices;
class CDependencyObject;
namespace DirectUI { enum class ManagedEvent : uint8_t; }

namespace XamlEventRegistration
{
    _Check_return_ HRESULT SetElementEventInterest(
        _In_ CDependencyObject* hElement,
        _In_ DirectUI::ManagedEvent nManagedEventIndex,
        _In_ bool bWantsToHandleEvent);

    _Check_return_ HRESULT SetStaticEventInterest(
        _In_ CCoreServices* pCore,
        _In_ DirectUI::ManagedEvent nManagedEventIndex,
        _In_ bool bWantsToHandleEvent);
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

class CDependencyObject;
interface IScriptObject;
class CEventArgs;
struct IInspectable;

#include <Indexes.g.h>

struct EventHandle
{
    KnownEventIndex index;

    EventHandle(KnownEventIndex eventIndex = KnownEventIndex::UnknownType_UnknownEvent)
    {
        index = eventIndex;
    }

    bool operator==(const EventHandle &other) const
    {
        return index == other.index;
    }

    bool operator!=(const EventHandle &other) const
    {
        return !operator==(other);
    }
};

// The dispatcher retains the argument while the event is queued.
struct EventDispatchArgs
{
    EventDispatchArgs(CEventArgs* nativeArgs) noexcept : native(nativeArgs) {}

    static EventDispatchArgs FromRuntime(IInspectable* args) noexcept
    {
        EventDispatchArgs result{ nullptr };
        result.runtime = args;
        return result;
    }

    CEventArgs* native;
    IInspectable* runtime = nullptr;
};

// Prototype for event handler methods which are implementally internally instead of script or outside code.
typedef HRESULT(__stdcall *INTERNAL_EVENT_HANDLER)(_In_ CDependencyObject* pSender, _In_ CEventArgs* pEventArgs);

//TODO - Move to Host layer?
// event call back mechanism, the parameter "pe" is the eventargs being sent
typedef HRESULT(__stdcall *EVENTPFN)(_In_ void* pControl,
    _In_opt_ CDependencyObject *pListener,
    _In_ EventHandle hEvent,
    _In_opt_ CDependencyObject *pSender,
    _In_ EventDispatchArgs args,
    _In_ XINT32 flags,
    _In_opt_ IScriptObject* pScriptObject,
    _In_opt_ INTERNAL_EVENT_HANDLER pInternalHandler);


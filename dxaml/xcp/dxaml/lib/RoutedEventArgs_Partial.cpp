// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "RoutedEventArgs.g.h"
#include "RoutedEventArgs.h"

DirectUI::RoutedEventArgs::~RoutedEventArgs()
{
    IGNOREHR(SetLocalSource(nullptr));
}

_Check_return_ HRESULT DirectUI::RoutedEventArgs::EndShutdown()
{
    IFC_RETURN(SetLocalSource(nullptr));
    IFC_RETURN(EventArgs::EndShutdown());
    return S_OK;
}

_Check_return_ HRESULT DirectUI::RoutedEventArgs::IsHandled(_Out_ bool* handled)
{
    IFCPTR_RETURN(handled);
    auto state = static_cast<CRoutedEventArgs*>(TryGetEventStateNoRef());
    *handled = state ? !!state->m_bHandled : m_localHandled;
    return S_OK;
}

_Check_return_ HRESULT DirectUI::RoutedEventArgs::SetHandled(bool handled)
{
    if (auto state = static_cast<CRoutedEventArgs*>(TryGetEventStateNoRef()))
    {
        state->m_bHandled = handled;
    }
    else
    {
        m_localHandled = handled;
    }
    return S_OK;
}

_Check_return_ HRESULT DirectUI::RoutedEventArgs::get_OriginalSourceImpl(_Outptr_ IInspectable** result)
{
    *result = nullptr;
    auto source = m_localSource;
    if (auto state = static_cast<CRoutedEventArgs*>(TryGetEventStateNoRef()))
    {
        IFC_RETURN(state->get_Source(source.ReleaseAndGetAddressOf()));
    }
    if (source)
    {
        IFC_RETURN(DependencyObject::GetRuntimeInterface(source.get(), result));
    }
    return S_OK;
}

_Check_return_ HRESULT DirectUI::RoutedEventArgs::put_OriginalSourceImpl(_In_opt_ IInspectable* value)
{
    auto source = ctl::query_interface_cast<xaml::IDependencyObject>(value);
    auto nativeSource = source ? static_cast<DependencyObject*>(source.Get())->GetHandle() : nullptr;
    if (auto state = static_cast<CRoutedEventArgs*>(TryGetEventStateNoRef()))
    {
        IFC_RETURN(state->put_Source(nativeSource));
    }
    else
    {
        IFC_RETURN(SetLocalSource(nativeSource));
    }
    return S_OK;
}

_Check_return_ HRESULT DirectUI::RoutedEventArgs::SetLocalSource(_In_opt_ CDependencyObject* source)
{
    if (source == m_localSource.get())
    {
        return S_OK;
    }
    // Take the new peg before releasing the source previously held by the event.
    if (source)
    {
        IFC_RETURN(source->PegManagedPeer());
    }
    auto previous = std::move(m_localSource);
    m_localSource = source;
    if (previous)
    {
        previous->UnpegManagedPeer();
    }
    return S_OK;
}

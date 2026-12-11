// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "RoutedEventArgs.g.h"

namespace DirectUI
{
    PARTIAL_CLASS(RoutedEventArgs)
    {
    public:
        ~RoutedEventArgs() override;
        _Check_return_ HRESULT EndShutdown() override;

        _Check_return_ HRESULT IsHandled(_Out_ bool* pHandled);
        _Check_return_ HRESULT SetHandled(_In_ bool bHandled);

        _Check_return_ HRESULT get_OriginalSourceImpl(_Outptr_ IInspectable** ppValue);
        _Check_return_ HRESULT put_OriginalSourceImpl(_In_ IInspectable* pValue);

    private:
        _Check_return_ HRESULT SetLocalSource(_In_opt_ CDependencyObject* source);

        // Routed arguments with WinRT-only properties still support the
        // inherited source and handled state.
        xref_ptr<CDependencyObject> m_localSource;
        bool m_localHandled = false;
    };
}

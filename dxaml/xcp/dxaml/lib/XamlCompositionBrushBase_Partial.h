// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "XamlCompositionBrushBase.g.h"

class CXamlCompositionBrush;

namespace DirectUI
{
    PARTIAL_CLASS(XamlCompositionBrushBase)
    {
    public:
        _Check_return_ HRESULT OnConnectedImpl();

        _Check_return_ HRESULT OnDisconnectedImpl();

        _Check_return_ HRESULT get_CompositionBrushImpl(_Outptr_result_maybenull_ WUComp::ICompositionBrush** ppValue);
        _Check_return_ HRESULT put_CompositionBrushImpl(_In_opt_ WUComp::ICompositionBrush* pValue);

        _Check_return_ HRESULT SetBrushForXamlRootImpl(_In_ IInspectable* contentRoot, _In_ WUComp::ICompositionBrush* brush);
        _Check_return_ HRESULT GetBrushForXamlRootImpl(_In_ IInspectable* contentRoot, _Outptr_result_maybenull_ WUComp::ICompositionBrush** brush);
        _Check_return_ HRESULT ClearCompositionBrushMapImpl();
        _Check_return_ HRESULT ClearBrushForXamlRootImpl(_In_ IInspectable* contentRoot, _In_ WUComp::ICompositionBrush* brush);

    private:
        friend class ::CXamlCompositionBrush;

        xaml_media::IXamlCompositionBrushBaseOverridesPrivate* GetPrivateOverridesNoRef();

        bool m_didQueryForPrivateOverrides = false;
        xaml_media::IXamlCompositionBrushBaseOverridesPrivate* m_privateOverridesNoRef{};
    };
}


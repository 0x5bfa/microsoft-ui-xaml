// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WeakReferenceSource.h"
#include "EventArgs.h" // uses CEventArgs
#include <type_traits>
#include <xref_ptr.h>

namespace DirectUI
{
    class __declspec(uuid("2ff30017-c6eb-448e-9b80-c9042d33ea5b")) EventArgs:
        public ctl::WeakReferenceSource
    {
    public:
        EventArgs();
        ~EventArgs() override;

        using RuntimeEventArgsType = EventArgs;
        static _Check_return_ HRESULT ActivateRuntimeEventArgs(_In_opt_ IInspectable* outer, _Outptr_ IInspectable** result);

        void SetEventState(_In_ CEventArgs* state)
        {
            m_eventState = state;
        }

        _Check_return_ HRESULT CopyEventState(_Outptr_ CEventArgs** state);

        template <typename T>
        _Check_return_ HRESULT CopyEventState(_Outptr_ T** state)
        {
            *state = nullptr;
            CEventArgs* native = nullptr;
            IFC_RETURN(CopyEventState(&native));
            *state = static_cast<T*>(native);
            return S_OK;
        }

        _Check_return_ HRESULT EndShutdown() override;

    protected:
        using ctl::WeakReferenceSource::Initialize;

        HRESULT QueryInterfaceImpl(_In_ REFIID iid, _Outptr_ void** ppObject) override;

        _Check_return_ HRESULT GetEventStateNoRef(_Outptr_ CEventArgs** state);
        CEventArgs* TryGetEventStateNoRef() const { return m_eventState.get(); }

    private:
        xref_ptr<CEventArgs> m_eventState;
    };

    template <typename T>
    _Check_return_ HRESULT MakeRuntimeFrameworkEventArgs(ctl::Internal::ComPtrRef<ctl::ComPtr<T>> result)
    {
        static_assert(std::is_same_v<T, typename T::RuntimeEventArgsType>);
        ctl::ComPtr<IInspectable> instance;
        IFC_RETURN(T::ActivateRuntimeEventArgs(nullptr, &instance));
        IFC_RETURN(instance.As(result));
        return S_OK;
    }
}

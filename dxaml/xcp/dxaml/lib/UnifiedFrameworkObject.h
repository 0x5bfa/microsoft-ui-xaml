// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CDependencyObject.h"
#include "ComObject.h"
#include "CreateParameters.h"
#include "DependencyObject.h"

#include <atomic>

namespace DirectUI
{
    template <typename TNative, typename TFramework>
    class UnifiedFrameworkObject : public TFramework, public TNative
    {
    public:
        explicit UnifiedFrameworkObject(_In_ CCoreServices* core, _In_opt_ IInspectable* outer)
            : TNative(core)
            , m_outer(outer)
        {
            this->SetUsesUnifiedFrameworkObject();
        }

        static _Check_return_ HRESULT Create(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters)
        {
            if (parameters->m_value.GetType() == valueString)
            {
                IFC_RETURN(E_NOTIMPL);
            }

            auto instance = ctl::ComObject<UnifiedFrameworkObject>::Allocate(
                parameters->m_outer, parameters->m_pCore, parameters->m_outer);
            const auto hr = CDependencyObject::ValidateAndInit(instance, object);
            if (FAILED(hr))
            {
                delete instance;
                IFC_RETURN(hr);
            }
            return S_OK;
        }

    protected:
        // ctl::ComObject implements COM counting through these members.
        using TFramework::AddRefImpl;
        using TFramework::ReleaseImpl;

    private:
        enum class FrameworkState
        {
            Unclaimed,
            Initializing,
            Connected,
            Disconnected,
        };

        KnownTypeIndex GetTypeIndex() const override
        {
            return TNative::GetTypeIndex();
        }

        DependencyObject* AcquireUnifiedFrameworkObject(_In_opt_ IInspectable* outer) override
        {
            auto expected = FrameworkState::Unclaimed;
            if (outer != m_outer || !m_frameworkState.compare_exchange_strong(expected, FrameworkState::Initializing))
            {
                return nullptr;
            }

            // The caller holds a native reference while taking ownership of the
            // WinRT subobject's initial COM reference.
            m_liveParts.fetch_add(1, std::memory_order_relaxed);
            return this;
        }

        DependencyObject* GetUnifiedFrameworkObject() const override
        {
            return m_frameworkState.load(std::memory_order_acquire) == FrameworkState::Connected
                ? const_cast<UnifiedFrameworkObject*>(this)
                : nullptr;
        }

        bool IsUnifiedFrameworkObjectDisconnected() const override
        {
            return m_frameworkState.load(std::memory_order_acquire) == FrameworkState::Disconnected;
        }

        CDependencyObject* GetUnifiedCoreObject() const override
        {
            return const_cast<UnifiedFrameworkObject*>(this);
        }

        void SetUnifiedFrameworkObjectConnected(bool connected) override
        {
            ASSERT(!connected || m_frameworkState.load(std::memory_order_relaxed) == FrameworkState::Initializing);
            m_frameworkState.store(connected ? FrameworkState::Connected : FrameworkState::Disconnected, std::memory_order_release);
        }

        void DestroyOnFinalNativeRelease() override
        {
            ReleasePart();
        }

        void DestroyOnFinalRelease() override
        {
            SetUnifiedFrameworkObjectConnected(false);
            ReleasePart();
        }

        void ReleasePart()
        {
            // Both subobjects stay constructed through their respective final-release
            // callbacks. Only the last callback destroys the complete object.
            if (m_liveParts.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

        std::atomic<FrameworkState> m_frameworkState{ FrameworkState::Unclaimed };
        std::atomic<unsigned int> m_liveParts{ 1 };
        IInspectable* const m_outer;
    };
}

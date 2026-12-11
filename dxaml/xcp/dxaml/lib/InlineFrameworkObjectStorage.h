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
    // The native object and its COM projection share an allocation. Their existing
    // reference counts still determine when each subobject is torn down.
    template <typename TNative, typename TFramework>
    class InlineFrameworkObjectStorage final
    {
        class Native final : public TNative
        {
        public:
            Native(InlineFrameworkObjectStorage& storage, _In_ CCoreServices* core)
                : TNative(core)
                , m_storage(storage)
            {
                this->SetUsesInlineFrameworkObject();
            }

            DependencyObject* AcquireInlineFrameworkObject(_In_opt_ IInspectable* outer) override
            {
                return m_storage.ConstructProjection(outer);
            }

        private:
            void DestroyOnFinalNativeRelease() override
            {
                m_storage.DestroyNative();
            }

            InlineFrameworkObjectStorage& m_storage;
        };

        class Framework : public TFramework
        {
        public:
            explicit Framework(InlineFrameworkObjectStorage& storage)
                : m_storage(storage)
            {
            }

        private:
            void DestroyOnFinalRelease() override
            {
                m_storage.DestroyProjection();
            }

            InlineFrameworkObjectStorage& m_storage;
        };

        using Projection = ctl::ComObject<Framework>;

    public:
        static _Check_return_ HRESULT Create(_Outptr_ CDependencyObject** object, _In_ CREATEPARAMETERS* parameters)
        {
            if (parameters->m_value.GetType() == valueString)
            {
                IFC_RETURN(E_NOTIMPL);
            }

            auto storage = new InlineFrameworkObjectStorage(parameters->m_pCore);
            const auto hr = CDependencyObject::ValidateAndInit(&storage->m_native, object);
            if (FAILED(hr))
            {
                storage->DestroyNative();
                IFC_RETURN(hr);
            }
            return S_OK;
        }

    private:
        explicit InlineFrameworkObjectStorage(_In_ CCoreServices* core)
            : m_native(*this, core)
        {
        }

        ~InlineFrameworkObjectStorage() {} // Both subobjects have already been destroyed.

        DependencyObject* ConstructProjection(_In_opt_ IInspectable* outer)
        {
            // The native object can acquire a new projection after its previous projection
            // dies. Keep the slot unavailable through reentrant initialization and destruction.
            if (m_hasProjection.exchange(true, std::memory_order_acq_rel))
            {
                return nullptr;
            }

            m_liveObjects.fetch_add(1, std::memory_order_relaxed);
            return Projection::ConstructInPlace(&m_projection, outer, *this);
        }

        void DestroyNative()
        {
            m_native.~Native();
            ReleaseStorage();
        }

        void DestroyProjection()
        {
            m_projection.~Projection();
            m_hasProjection.store(false, std::memory_order_release);
            ReleaseStorage();
        }

        void ReleaseStorage()
        {
            if (m_liveObjects.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

        std::atomic<unsigned int> m_liveObjects{ 1 };
        std::atomic<bool> m_hasProjection{ false };

        union { Native m_native; };
        union { Projection m_projection; };
    };
}

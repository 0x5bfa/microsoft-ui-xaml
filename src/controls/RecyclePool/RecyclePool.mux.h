// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RecyclePool.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RecyclePool : mux::runtime::Tracked<RecyclePool,
        generated::RecyclePoolT<RecyclePool, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Element = Xaml::UIElement;
        void PutElement(Element const& element, hstring const& key, Element const& owner = nullptr)
        {
            overridable().PutElementCore(element, key, owner);
        }
        Element TryGetElement(hstring const& key, Element const& owner = nullptr)
        {
            return overridable().TryGetElementCore(key, owner);
        }
        void PutElementCore(Element const&, hstring const&, Element const&);
        Element TryGetElementCore(hstring const&, Element const&);
    private:
        struct Entry
        {
            explicit Entry(mux::runtime::Lifetime& owner) : element(owner) {}
            mux::runtime::tracker_ref<Element> element;
            weak_ref<Controls::Panel> panel;
        };
        std::map<hstring, std::vector<std::unique_ptr<Entry>>> pool;
    };
}

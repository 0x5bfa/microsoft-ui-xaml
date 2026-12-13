// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RecyclingElementFactory.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RecyclingElementFactory : generated::RecyclingElementFactoryT<RecyclingElementFactory>
    {
        using Map = winrt::Windows::Foundation::Collections::IMap<hstring, Xaml::DataTemplate>;
        Controls::RecyclePool RecyclePool();
        void RecyclePool(Controls::RecyclePool const& value) { pool.set(value); }
        Map Templates();
        void Templates(Map const& value) { templates.set(value); }
        hstring OnSelectTemplateKeyCore(Object const&, Xaml::UIElement const&);
        Xaml::UIElement GetElementCore(Xaml::ElementFactoryGetArgs const&) override;
        void RecycleElementCore(Xaml::ElementFactoryRecycleArgs const&) override;
    private:
        mux::runtime::tracker_ref<Controls::RecyclePool> pool{ tracking };
        mux::runtime::tracker_ref<Map> templates{ tracking };
        std::vector<std::pair<weak_ref<Xaml::UIElement>, hstring>> keys;
    };
}

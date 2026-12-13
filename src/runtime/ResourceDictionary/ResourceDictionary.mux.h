// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ResourceDictionary.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ResourceDictionary : ResourceDictionaryT<ResourceDictionary, DependencyObject>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        using Map = winrt::Windows::Foundation::Collections::IMap<Object, Object>;
        using List = winrt::Windows::Foundation::Collections::IVector<Xaml::ResourceDictionary>;
        Uri Source() { return source; }
        void Source(Uri const& value);
        List MergedDictionaries() { return merged; }
        Map ThemeDictionaries();
        Object Lookup(Object const& key);
        uint32_t Size() { return uint32_t(items.size() + deferred.size()); }
        bool HasKey(Object const& key);
        Xaml::ResourceDictionary find(Object const& key, Xaml::FrameworkElement const& target = nullptr);
        Object lookup_local(hstring const& name);
        bool themeMap{};
        auto GetView()
        {
            while (!deferred.empty()) Lookup(box_value(deferred.begin()->first));
            auto map = single_threaded_map<Object, Object>();
            for (auto& [name, item] : items) map.Insert(box_value(name), item.get());
            return map.GetView();
        }
        auto First() { return GetView().First(); }
        bool Insert(Object const& key, Object const& value);
        void Remove(Object const& key);
        void Clear() { items.clear(); deferred.clear(); refresh(); }
        void refresh();
        using Create = std::function<Object(Xaml::ResourceDictionary const&)>;
        std::map<hstring, Create> deferred;
        std::set<hstring> realizing;
        void watch(Xaml::FrameworkElement const&);
        Uri source{ nullptr };
        List merged = single_threaded_vector<Xaml::ResourceDictionary>();
        mux::runtime::tracker_ref<Xaml::ResourceDictionary> themes{ tracking };
        std::map<hstring, mux::runtime::tracker_ref<Object>> items;
        std::vector<weak_ref<Xaml::FrameworkElement>> watchers;
    };
}

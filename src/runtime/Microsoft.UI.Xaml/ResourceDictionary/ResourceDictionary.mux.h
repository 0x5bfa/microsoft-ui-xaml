// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

#include "ResourceDictionary.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ResourceDictionary : ResourceDictionaryT<ResourceDictionary, DependencyObject>
    {
        struct Key
        {
            hstring name;
            bool type{};
            Key(hstring const& value, bool implicit = false) : name(value), type(implicit) {}
            static Key from(Object const& value)
            {
                using Type = mux::runtime::TypeName;
                if (auto info = value.try_as<winrt::Windows::Foundation::IReference<Type>>())
                    return { info.Value().Name, true };
                return unbox_value<hstring>(value);
            }
            Object box() const
            {
                if (type) return box_value(mux::runtime::TypeName{ name, winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata });
                return box_value(name);
            }
            bool operator<(Key const& other) const
            {
                return type == other.type ? name < other.name : type < other.type;
            }
        };

        using Uri = winrt::Windows::Foundation::Uri;
        using Map = winrt::Windows::Foundation::Collections::IMap<Object, Object>;
        using List = winrt::Windows::Foundation::Collections::IVector<Xaml::ResourceDictionary>;
        Uri Source() { return source; }
        void Source(Uri const& value);
        List MergedDictionaries();
        Map ThemeDictionaries();
        Object Lookup(Object const& key);
        uint32_t Size() { return uint32_t(items.size() + deferred.size()); }
        bool HasKey(Object const& key);
        Xaml::ResourceDictionary find(Object const& key, Xaml::FrameworkElement const& target = nullptr);
        Object lookup_local(Key name);
        bool themeMap{}, loading{};
        auto GetView()
        {
            while (!deferred.empty()) lookup_local(deferred.begin()->first);
            auto map = single_threaded_map<Object, Object>();
            for (auto& [name, item] : items) map.Insert(name.box(), item.get());
            return map.GetView();
        }
        auto First() { return GetView().First(); }
        bool Insert(Object const& key, Object const& value);
        void Remove(Object const& key);
        void Clear();
        bool store_item(Key const&, Object const&);
        void refresh();
        using Create = std::function<Object(Xaml::ResourceDictionary const&)>;
        std::map<Key, Create> deferred;
        std::set<Key> realizing;
        void watch(Xaml::FrameworkElement const&);
        Uri source{ nullptr };
        List merged{ nullptr };
        mux::runtime::tracker_ref<Xaml::ResourceDictionary> themes{ tracking };
        std::map<Key, mux::runtime::tracker_ref<Object>> items;
        std::vector<weak_ref<Xaml::FrameworkElement>> watchers;
    };
}

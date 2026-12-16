// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "DependencyProperty.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEvent/RoutedEvent.h"
#include "runtime/Microsoft.UI.Xaml/PropertyMetadata/PropertyMetadata.h"
#include "runtime/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"

namespace mux::runtime
{
    namespace
    {
        struct Unset : winrt::implements<Unset, winrt::Windows::Foundation::IStringable>
        {
            winrt::hstring ToString() const { return L"DependencyProperty.UnsetValue"; }
        };

        struct Registration
        {
            winrt::hstring owner, name;
            TypeName type;
            xaml::PropertyMetadata metadata{ nullptr };
            Property info{};
        };

        struct Identifiers
        {
            std::map<Property const*, Identifier> byDescriptor;
            std::map<void*, Property const*> byIdentity;
            std::map<Property const*, std::unique_ptr<Registration>> registered;
            std::map<std::wstring_view, xaml::RoutedEvent> events;
            Object unset{ nullptr };
        };

        std::mutex guard;
        Identifiers identifiers;
    }

    xaml::RoutedEvent event_id(std::wstring_view name, xaml::implementation::RoutedEvent::Add add)
    {
        std::scoped_lock lock(guard);
        auto& events = identifiers.events;
        if (auto entry = events.find(name); entry != events.end()) return entry->second;
        return events.emplace(name, winrt::make<xaml::implementation::RoutedEvent>(name, add)).first->second;
    }

    Identifier property(Property const& descriptor)
    {
        std::scoped_lock lock(guard);
        auto& values = identifiers.byDescriptor;
        if (auto i = values.find(&descriptor); i != values.end()) return i->second;
        auto id = winrt::make<xaml::implementation::DependencyProperty>(descriptor);
        values.emplace(&descriptor, id);
        identifiers.byIdentity.emplace(winrt::get_abi(id), &descriptor);
        return id;
    }

    Property const& descriptor(Identifier const& id)
    {
        std::scoped_lock lock(guard);
        auto i = identifiers.byIdentity.find(winrt::get_abi(id));
        if (i == identifiers.byIdentity.end()) throw winrt::hresult_invalid_argument();
        return *i->second;
    }

    Object unset_value()
    {
        std::scoped_lock lock(guard);
        if (!identifiers.unset) identifiers.unset = winrt::make<Unset>();
        return identifiers.unset;
    }

    Identifier register_property(winrt::hstring const& name, TypeName const& type, TypeName const& owner,
        xaml::PropertyMetadata const& meta, bool attached)
    {
        if (name.empty() || type.Name.empty() || owner.Name.empty()) throw winrt::hresult_invalid_argument();
        auto item = std::make_unique<Registration>();
        item->owner = owner.Name;
        item->name = name;
        item->type = type;
        item->metadata = meta ? meta : winrt::make<xaml::implementation::PropertyMetadata>(Object{ nullptr });
        item->info = { item->owner, item->name, 0, 0, false, attached, true, nullptr,
            &values_equal<Object>, &validate_value<Object>, &applies_to<xaml::DependencyObject>, nullptr };
        if (type.Name == L"Int32")
        {
            item->info.validate = &validate_value<int32_t>;
            item->info.equal = &values_equal<int32_t>;
        }
        auto key = &item->info;
        {
            std::scoped_lock lock(guard);
            for (auto& [other, entry] : identifiers.registered)
                if (entry->name == name && entry->owner == owner.Name) throw winrt::hresult_invalid_argument();
            identifiers.registered.emplace(key, std::move(item));
        }
        return property(*key);
    }

    Identifier registered_property(Object const& target, std::wstring_view name)
    {
        auto type = winrt::get_class_name(target);
        Property const* match{};
        {
            std::scoped_lock lock(guard);
            for (auto& [key, entry] : identifiers.registered)
                if (key->name == name && (key->attached || key->owner == type)) { match = key; break; }
        }
        return match ? property(*match) : nullptr;
    }

    Identifier find_attached_property(Object const& target, std::wstring_view owner, std::wstring_view name)
    {
        auto matches = [&](Property const& key)
        {
            return key.attached && key.name == name && key.applies(target) &&
                (key.owner == owner || key.owner.substr(key.owner.rfind(L'.') + 1) == owner);
        };
        for (auto key : properties)
            if (matches(*key)) return property(*key);

        Property const* match{};
        {
            std::scoped_lock lock(guard);
            for (auto const& [key, entry] : identifiers.registered)
                if (matches(*key))
                {
                    if (match) return nullptr;
                    match = key;
                }
        }
        return match ? property(*match) : nullptr;
    }

    xaml::PropertyMetadata metadata(Property const& key)
    {
        if (key.initial) return winrt::make<xaml::implementation::PropertyMetadata>(key.initial());
        std::scoped_lock lock(guard);
        return identifiers.registered.at(&key)->metadata;
    }

    Object initial_value(Property const& key)
    {
        if (key.initial) return key.initial();
        auto info = metadata(key);
        if (auto create = info.CreateDefaultValueCallback()) return create();
        return info.DefaultValue();
    }

    void metadata_changed(Identifier const& dp, xaml::DependencyObject const& sender, Object const& old, Object const& next)
    {
        auto info = metadata(descriptor(dp));
        auto callback = winrt::get_self<xaml::implementation::PropertyMetadata>(info)->callback;
        if (callback) callback(sender, winrt::make<xaml::implementation::DependencyPropertyChangedEventArgs>(dp, old, next));
    }

    void release_identifiers()
    {
        Identifiers old;
        std::scoped_lock lock(guard);
        std::swap(old, identifiers);
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::RoutedEvent RoutedEvent::get(std::wstring_view name, Add add)
    {
        return mux::runtime::event_id(name, add);
    }
}

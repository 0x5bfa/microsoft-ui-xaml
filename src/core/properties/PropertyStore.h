// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "core/lifetime/Lifetime.h"

#include <map>
#include <optional>
#include <winrt/Windows.Foundation.h>

namespace mux::runtime
{
    enum class PropertySource { Inherited, Style, Template, Local, Animation, Coercion };

    template<class Key>
    class PropertyStore
    {
        using Object = winrt::Windows::Foundation::IInspectable;

    public:
        std::optional<Object> effective(Key const& key, PropertySource top)
        {
            for (int layer = int(top); layer >= 0; --layer)
            {
                if (auto value = read(key, PropertySource(layer))) return value;
            }
            return std::nullopt;
        }

        std::optional<Object> read(Key const& key, PropertySource source)
        {
            auto& layer = m_layers[int(source)];
            auto entry = layer.find(&key);
            if (entry == layer.end()) return std::nullopt;
            return entry->second.get();
        }

        bool contains(Key const& key, PropertySource source) const
        {
            return m_layers[int(source)].contains(&key);
        }

        bool overrides(Key const& key, PropertySource source) const
        {
            for (int layer = int(PropertySource::Coercion); layer > int(source); --layer)
            {
                if (contains(key, PropertySource(layer))) return true;
            }
            return false;
        }

        void set(Key const& key, PropertySource source, Lifetime& owner, Object const& value)
        {
            auto& layer = m_layers[int(source)];
            auto [entry, inserted] = layer.try_emplace(&key, owner);
            try { entry->second.set(value); }
            catch (...)
            {
                if (inserted) layer.erase(entry);
                throw;
            }
        }

        void erase(Key const& key, PropertySource source)
        {
            m_layers[int(source)].erase(&key);
        }

    private:
        std::map<Key const*, tracker_ref<Object>> m_layers[int(PropertySource::Coercion) + 1];
    };
}

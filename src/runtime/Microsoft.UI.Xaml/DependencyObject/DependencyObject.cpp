// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.h"
#include "runtime/Microsoft.UI.Xaml.Media/ThemeShadow/ShadowReceivers.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "DependencyObject.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;

    Object DependencyObject::effective(Property const& key, Source top)
    {
        tracking.check_thread();
        for (int i = int(top); i >= 0; --i)
        {
            auto& layer = m_values[i];
            if (auto it = layer.find(&key); it != layer.end()) return it->second.get();
        }
        return initial(key);
    }

    Object DependencyObject::GetValue(Identifier const& dp)
    {
        return effective(descriptor(dp));
    }

    Object DependencyObject::ReadLocalValue(Identifier const& dp)
    {
        tracking.check_thread();
        auto& local = m_values[int(Source::Local)];
        auto entry = local.find(&descriptor(dp));
        return entry == local.end() ? unset_value() : entry->second.get();
    }

    void DependencyObject::SetValue(Identifier const& dp, Object const& value)
    {
        auto& key = descriptor(dp);
        if (!key.writable) throw hresult_invalid_argument();
        update(key, Source::Local, value);
        local_write(key, false);
    }

    void DependencyObject::ClearValue(Identifier const& dp)
    {
        auto& key = descriptor(dp);
        if (!key.writable) throw hresult_invalid_argument();
        update(key, Source::Local, std::nullopt);
        local_write(key, true);
    }

    void DependencyObject::update(Property const& key, Source source, std::optional<Object> const& value)
    {
        tracking.check_thread();
        auto pin = get_strong();
        if (!key.applies(pin.as<Object>())) throw hresult_invalid_argument();
        auto& layer = m_values[int(source)];
        if (!value && !layer.contains(&key)) return;
        Object normalized{ nullptr };
        if (value)
        {
            try { key.validate(*value); }
            catch (hresult_invalid_argument const&)
            {
                throw hresult_invalid_argument(L"Invalid value for " + hstring(key.owner) + L"." + hstring(key.name));
            }
            normalized = key.coerce ? key.coerce(*value) : *value;
        }
        auto old = effective(key);
        bool visible = true;
        for (int i = int(Source::Coercion); i > int(source); --i)
            visible &= !m_values[i].contains(&key);
        auto next = !visible ? old : value ? normalized :
            source == Source::Inherited ? initial(key) : effective(key, Source(int(source) - 1));
        bool different = !key.equal(old, next);
        if (different) replacing(key, old, next);
        Xaml::UIElementWeakCollection previousReceivers{ nullptr }, newReceivers{ nullptr };
        Visual caster{ nullptr };
        if (different && &key == &UIElement::ShadowDescriptor)
        {
            caster = pin.as<Visual>();
            previousReceivers = shadow_receivers(old.try_as<Media::ThemeShadow>());
            newReceivers = add_shadow_caster(next.try_as<Media::ThemeShadow>(), caster);
        }
        try
        {
            if (!value) layer.erase(&key);
            else
            {
                auto [entry, inserted] = layer.try_emplace(&key, tracking);
                try { entry->second.set(normalized); }
                catch (...)
                {
                    if (inserted) layer.erase(entry);
                    throw;
                }
            }
        }
        catch (...)
        {
            remove_shadow_caster(newReceivers, caster);
            throw;
        }
        if (previousReceivers) remove_shadow_caster(previousReceivers, caster);
        if (different) notify(key, property(key), old, next);
    }

    int64_t DependencyObject::RegisterPropertyChangedCallback(Identifier const& dp, Callback const& callback)
    {
        tracking.check_thread();
        if (!callback) throw hresult_invalid_argument();
        auto token = ++m_token;
        m_callbacks.try_emplace(token, tracking, descriptor(dp), callback);
        retain_publication();
        return token;
    }

    void DependencyObject::UnregisterPropertyChangedCallback(Identifier const& dp, int64_t token)
    {
        tracking.check_thread();
        auto it = m_callbacks.find(token);
        if (it != m_callbacks.end() && &it->second.property == &descriptor(dp)) m_callbacks.erase(it);
    }

    void DependencyObject::notify(Property const& property, Identifier const& dp, Object const& old, Object const& next)
    {
        replaced(property, old, next);
        changed(property);
        if (!property.initial) metadata_changed(dp, get_strong().as<Xaml::DependencyObject>(), old, next);
        if (m_callbacks.empty()) return;
        auto self = get_strong().as<Xaml::DependencyObject>();
        // Each callback may unsubscribe itself, change another value or
        // release the last external reference. Defer new subscriptions.
        auto limit = m_token;
        int64_t last{};
        for (;;)
        {
            auto it = m_callbacks.upper_bound(last);
            if (it == m_callbacks.end() || it->first > limit) break;
            last = it->first;
            if (&it->second.property == &property) it->second.callback.get()(self, dp);
        }
    }

    void DependencyObject::RemoveEvent(std::wstring_view name, event_token token) noexcept
    {
        auto it = m_events.find(token.value);
        if (it != m_events.end() && it->second->name == name) m_events.erase(it);
    }
}

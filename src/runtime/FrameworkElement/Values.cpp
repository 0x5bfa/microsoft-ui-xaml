// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace mux::runtime
{
    Identifier registered_property(Object const&, std::wstring_view);
    Identifier find_property(Object const& target, std::wstring_view name)
    {
        for (auto key : properties)
            if (!key->attached && key->name == name && key->applies(target)) return property(*key);
        return registered_property(target, name);
    }
}

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    using namespace mux::runtime;

    BindingExpression::~BindingExpression() { disconnect(); }
    void BindingExpression::disconnect() noexcept
    {
        for (auto& s : subscriptions)
        {
            try
            {
                if (auto source = s.source.get()) source.UnregisterPropertyChangedCallback(s.dp, s.token);
            }
            catch (hresult_error const&) { /* The source apartment has closed. */ }
        }
        subscriptions.clear();
    }

    void BindingExpression::refresh()
    {
        auto owner = target.get();
        if (!owner || busy) return;
        busy = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ busy };
        disconnect();
        auto binding = definition.get();
        auto data = get_self<Binding>(binding);
        auto value = data->hasSource ? binding.Source() : binding.ElementName().empty() ?
            owner.DataContext() : owner.FindName(binding.ElementName());
        item.set(value);
        auto path = binding.Path() ? binding.Path().Path() : hstring{};
        std::wstring_view remaining{ path };
        bool found = true;
        while (!remaining.empty() && remaining != L".")
        {
            auto dot = remaining.find(L'.');
            auto source = value.try_as<Source>();
            auto key = source ? find_property(source, remaining.substr(0, dot)) : nullptr;
            if (!key) { found = false; break; }
            if (binding.Mode() != Data::BindingMode::OneTime)
            {
                auto token = source.RegisterPropertyChangedCallback(key, [weak = public_weak<BindingExpression>()](auto&, auto&)
                {
                    if (auto self = weak.get()) self->refresh();
                });
                subscriptions.push_back({ make_weak(source), key, token });
            }
            value = source.GetValue(key);
            if (dot == std::wstring_view::npos) break;
            remaining.remove_prefix(dot + 1);
        }
        if (found && binding.Converter())
            value = binding.Converter().Convert(value, {}, binding.ConverterParameter(), binding.ConverterLanguage());
        if (found && !value && data->hasTargetNullValue) value = binding.TargetNullValue();
        if (!found || value == unset_value())
        {
            if (!data->hasFallbackValue) { owner.ClearValue(dp); return; }
            value = binding.FallbackValue();
        }
        owner.SetValue(dp, value);
    }

    void BindingExpression::UpdateSource()
    {
        if (busy || subscriptions.empty() || definition.get().Mode() != Data::BindingMode::TwoWay) return;
        auto last = subscriptions.back();
        auto owner = target.get();
        auto source = last.source.get();
        if (!source || !owner) return;
        auto value = owner.GetValue(dp);
        auto binding = definition.get();
        if (auto converter = binding.Converter())
            value = converter.ConvertBack(value, {}, binding.ConverterParameter(), binding.ConverterLanguage());
        source.SetValue(last.dp, value);
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;
    using Expr = Data::implementation::BindingExpression;

    void FrameworkElement::SetBinding(Identifier const& dp, Data::BindingBase const& value)
    {
        auto& key = descriptor(dp);
        auto binding = value.as<Data::Binding>();
        if (!binding || !key.writable || !key.applies(self())) throw hresult_invalid_argument();
        auto expr = make_self<Expr>(element(), dp, binding);
        if (auto previous = GetBindingExpression(dp)) get_self<Expr>(previous)->detach();
        bindings.try_emplace(&key, tracking).first->second.set(expr.as<Expression>());
        expr->refresh();
    }

    FrameworkElement::Expression FrameworkElement::GetBindingExpression(Identifier const& dp)
    {
        auto it = bindings.find(&descriptor(dp));
        return it == bindings.end() ? nullptr : it->second.get();
    }

    void FrameworkElement::local_write(Property const& key, bool clear)
    {
        auto it = bindings.find(&key);
        if (it == bindings.end()) return;
        auto expression = it->second.get();
        auto impl = get_self<Expr>(expression);
        if (impl->busy) return;
        auto binding = expression.ParentBinding();
        if (!clear && binding.Mode() == Data::BindingMode::TwoWay)
        {
            if (binding.UpdateSourceTrigger() != Data::UpdateSourceTrigger::Explicit) impl->UpdateSource();
            return;
        }
        impl->detach();
        bindings.erase(it);
    }

    void FrameworkElement::refresh_bindings()
    {
        std::vector<Expression> current;
        for (auto& [key, entry] : bindings) current.push_back(entry.get());
        for (auto& item : current)
            if (!get_self<Data::implementation::Binding>(item.ParentBinding())->hasSource) get_self<Expr>(item)->refresh();
    }

    void FrameworkElement::context_changed()
    {
        auto owner = parent.get().try_as<Element>();
        update(DataContextDescriptor, Source::Inherited, owner ? std::optional<Object>{ owner.DataContext() } : std::nullopt);
        refresh_resources();
    }

    void FrameworkElement::replacing(Property const& key, Object const&, Object const& value)
    {
        if (&key == &StyleDescriptor && value) value.as<Xaml::Style>().Seal();
    }

    void FrameworkElement::replaced(Property const& key, Object const& old, Object const& value)
    {
        UIElement::replaced(key, old, value);
        if (&key == &DataContextDescriptor)
        {
            refresh_bindings();
            auto args = make<DataContextChangedEventArgs>(value);
            raise<winrt::Windows::Foundation::TypedEventHandler<Element, Xaml::DataContextChangedEventArgs>>(
                L"Microsoft.UI.Xaml.FrameworkElement.DataContextChanged", element(), args);
            for (auto& child : children()) node(child).context_changed();
        }
        if (&key == &StyleDescriptor) apply_style(value.try_as<Xaml::Style>());
    }

    void FrameworkElement::apply_style(Xaml::Style const& style)
    {
        std::map<Property const*, Object> next;
        for (auto current = style; current; current = current.BasedOn())
        {
            for (auto const& item : current.Setters())
            {
                auto setter = item.as<Xaml::Setter>();
                auto& key = descriptor(setter.Property());
                if (!key.writable || &key == &StyleDescriptor || !key.applies(self())) throw hresult_invalid_argument();
                next.try_emplace(&key, setter.Value());
            }
        }
        auto old = std::move(styled);
        styled.clear();
        for (auto& [key, value] : next) styled.insert(key);
        for (auto key : old) if (!next.contains(key)) update(*key, Source::Style, std::nullopt);
        for (auto& [key, value] : next) update(*key, Source::Style, value);
    }

    FrameworkElement::Dictionary FrameworkElement::Resources()
    {
        if (!resources.get()) resources.set(make<ResourceDictionary>());
        return resources.get();
    }

    void FrameworkElement::Resources(Dictionary const& value)
    {
        resources.set(value);
        refresh_resources();
    }

    void FrameworkElement::SetThemeResourceBinding(Identifier const& dp, hstring const& name)
    {
        resource_keys[&descriptor(dp)] = name;
        refresh_resources();
    }

    void FrameworkElement::refresh_resources()
    {
        auto keys = resource_keys;
        for (auto& [property, name] : keys)
        {
            auto key = box_value(name);
            std::optional<Object> value;
            for (auto current = element(); current; current = node(current).parent.get().try_as<Element>())
            {
                auto dict = current.Resources();
                get_self<ResourceDictionary>(dict)->watch(element());
                if (dict.HasKey(key)) { value = dict.Lookup(key); break; }
            }
            update(*property, Source::Local, value);
        }
        for (auto& child : children())
            if (auto fe = child.try_as<Element>()) get_self<FrameworkElement>(fe)->refresh_resources();
    }

    void ResourceDictionary::watch(Xaml::FrameworkElement const& value)
    {
        for (auto& w : watchers) if (w.get() == value) return;
        watchers.emplace_back(value);
    }

    void ResourceDictionary::refresh()
    {
        std::erase_if(watchers, [](auto& w) { return !w.get(); });
        auto copy = watchers;
        for (auto& w : copy) if (auto fe = w.get()) get_self<FrameworkElement>(fe)->refresh_resources();
    }

    bool ResourceDictionary::Insert(Object const& key, Object const& value)
    {
        auto [entry, added] = items.try_emplace(unbox_value<hstring>(key), tracking);
        entry->second.set(value);
        refresh();
        return !added;
    }

    void ResourceDictionary::Remove(Object const& key)
    {
        if (!items.erase(unbox_value<hstring>(key))) throw hresult_out_of_bounds();
        refresh();
    }

    bool ResourceDictionary::HasKey(Object const& key)
    {
        if (items.contains(unbox_value<hstring>(key))) return true;
        for (auto const& dict : merged) if (dict.HasKey(key)) return true;
        return false;
    }

    Object ResourceDictionary::Lookup(Object const& key)
    {
        auto it = items.find(unbox_value<hstring>(key));
        if (it != items.end()) return it->second.get();
        for (auto i = merged.Size(); i > 0; --i)
        {
            auto dict = merged.GetAt(i - 1);
            if (dict.HasKey(key)) return dict.Lookup(key);
        }
        throw hresult_out_of_bounds();
    }

    void ResourceDictionary::Source(Uri const& value)
    {
        if (value) Xaml::Application::LoadComponent(get_strong().as<Object>(), value);
        source = value;
    }
}

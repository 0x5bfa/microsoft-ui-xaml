// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_VALUES)
    ResourceDictionary::List ResourceDictionary::MergedDictionaries()
    {
        if (!merged)
        {
            auto list = single_threaded_observable_vector<Xaml::ResourceDictionary>();
            list.VectorChanged([weak = public_weak<ResourceDictionary>()](auto const&, auto const&)
            {
                if (auto self = weak.get()) self->refresh();
            });
            merged = list.as<List>();
        }
        return merged;
    }

    ResourceDictionary::Map ResourceDictionary::ThemeDictionaries()
    {
        // Boxed string keys must compare by value, even across ABI calls.
        if (!themes.get())
        {
            auto map = make_self<ResourceDictionary>();
            map->themeMap = true;
            map->watchers = watchers;
            themes.set(map.as<Xaml::ResourceDictionary>());
        }
        return themes.get().as<Map>();
    }

    void ResourceDictionary::watch(Xaml::FrameworkElement const& value)
    {
        for (auto& w : watchers) if (w.get() == value) return;
        watchers.emplace_back(value);
    }

    void ResourceDictionary::refresh()
    {
        if (loading) return;
        std::erase_if(watchers, [](auto& w) { return !w.get(); });
        auto copy = watchers;
        for (auto& w : copy) if (auto fe = w.get()) get_self<FrameworkElement>(fe)->refresh_resources();
    }

    bool ResourceDictionary::store_item(Key const& name, Object const& value)
    {
        auto old = items.find(name);
        auto previous = old == items.end() ? Object{ nullptr } : old->second.get();
        auto visual = value.try_as<Xaml::UIElement>();
        if (visual && previous != value && (visual.XamlRoot() || UIElement::node(visual).association.get()))
            throw hresult_error(HRESULT(0x800F1000), L"Element already has an owner"); // E_NER_INVALID_OPERATION

        auto [entry, added] = items.try_emplace(name, tracking);
        try { entry->second.set(value); }
        catch (...) { if (added) items.erase(entry); throw; }
        if (previous != value)
        {
            if (auto child = previous.try_as<Xaml::UIElement>()) UIElement::node(child).association = {};
            if (visual) UIElement::node(visual).association = get_strong().as<Xaml::DependencyObject>();
        }
        return deferred.erase(name) != 0 || !added;
    }

    bool ResourceDictionary::Insert(Object const& key, Object const& value)
    {
        bool replaced = store_item(Key::from(key), value);
        refresh();
        return replaced;
    }

    void ResourceDictionary::Remove(Object const& key)
    {
        auto name = Key::from(key);
        if (auto entry = items.find(name); entry != items.end())
        {
            if (auto child = entry->second.get().try_as<Xaml::UIElement>()) UIElement::node(child).association = {};
            items.erase(entry);
        }
        else if (!deferred.erase(name)) throw hresult_out_of_bounds();
        refresh();
    }

    void ResourceDictionary::Clear()
    {
        for (auto& [name, item] : items)
            if (auto child = item.get().try_as<Xaml::UIElement>()) UIElement::node(child).association = {};
        items.clear();
        deferred.clear();
        refresh();
    }

    Xaml::ResourceDictionary ResourceDictionary::find(Object const& key, Xaml::FrameworkElement const& target)
    {
        auto name = Key::from(key);
        auto theme = target ? target.ActualTheme() : Xaml::ElementTheme::Default;
        if (theme == Xaml::ElementTheme::Default) theme = FrameworkElement::DefaultActualTheme();
        HIGHCONTRASTW contrast{ sizeof(HIGHCONTRASTW) };
        bool highContrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
            (contrast.dwFlags & HCF_HIGHCONTRASTON);
        std::set<ResourceDictionary*> visited;
        auto search = [&](auto&& search, Xaml::ResourceDictionary const& value) -> Xaml::ResourceDictionary
        {
            auto dict = get_self<ResourceDictionary>(value);
            if (!visited.insert(dict).second) return nullptr;
            if (target) dict->watch(target);
            if (dict->items.contains(name) || dict->deferred.contains(name)) return value;
            for (auto i = dict->merged ? dict->merged.Size() : 0; i > 0; --i)
                if (auto found = search(search, dict->merged.GetAt(i - 1))) return found;
            if (auto map = dict->themes.get())
            {
                auto entries = get_self<ResourceDictionary>(map);
                if (target) entries->watch(target);
                auto branch = [&](hstring const& key) -> Xaml::ResourceDictionary
                {
                    if (!entries->items.contains(key) && !entries->deferred.contains(key)) return nullptr;
                    return entries->lookup_local(key).try_as<Xaml::ResourceDictionary>();
                };
                bool light = theme == Xaml::ElementTheme::Light;
                Xaml::ResourceDictionary selected{ nullptr };
                if (highContrast)
                {
                    selected = branch(light ? L"HighContrastWhite" : L"HighContrastBlack");
                    if (!selected) selected = branch(L"HighContrast");
                }
                if (!selected) selected = branch(light ? L"Light" : L"Dark");
                if (!selected) selected = branch(L"Default");
                if (selected) return search(search, selected);
            }
            return nullptr;
        };
        return search(search, get_strong().as<Xaml::ResourceDictionary>());
    }

    bool ResourceDictionary::HasKey(Object const& key)
    {
        if (find(key)) return true;
        auto system = Application::system_resources();
        return system && !!get_self<ResourceDictionary>(system)->find(key);
    }

    Object ResourceDictionary::Lookup(Object const& key)
    {
        auto dict = find(key);
        if (!dict) if (auto system = Application::system_resources()) dict = get_self<ResourceDictionary>(system)->find(key);
        if (!dict) throw hresult_error(E_FAIL);
        return get_self<ResourceDictionary>(dict)->lookup_local(Key::from(key));
    }

    Object ResourceDictionary::lookup_local(Key name)
    {
        if (auto it = items.find(name); it != items.end()) return it->second.get();
        if (auto it = deferred.find(name); it != deferred.end())
        {
            auto create = it->second;
            if (!realizing.insert(name).second) throw hresult_invalid_argument(L"Circular XBF resource");
            struct Reset
            {
                std::set<Key>& active;
                Key const& key;
                ~Reset() { active.erase(key); }
            } reset{ realizing, name };
            auto value = create(get_strong().as<Xaml::ResourceDictionary>());
            if (auto existing = items.find(name); existing != items.end()) return existing->second.get();
            if (deferred.contains(name)) store_item(name, value);
            return value;
        }
        throw hresult_out_of_bounds();
    }

    void ResourceDictionary::Source(Uri const& value)
    {
        if (loading) throw hresult_illegal_method_call();
        auto branches = themes.get();
        auto map = branches ? get_self<ResourceDictionary>(branches) : nullptr;
        auto reset = [&]
        {
            loading = false;
            if (map) map->loading = false;
            refresh();
        };
        loading = true;
        try
        {
            if (map)
            {
                map->loading = true;
                map->Clear();
            }
            if (merged) merged.Clear();
            Clear();
            source = nullptr;
            if (value) Xaml::Application::LoadComponent(get_strong().as<Object>(), value);
            source = value;
        }
        catch (...) { reset(); throw; }
        reset();
    }
#else
#include "ResourceDictionary.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    ResourceDictionary::Uri ResourceDictionary::Source() { return source; }

    uint32_t ResourceDictionary::Size() { return uint32_t(items.size() + deferred.size()); }

    winrt::Windows::Foundation::Collections::IMapView<ResourceDictionary::Object, ResourceDictionary::Object> ResourceDictionary::GetView()
        {
            while (!deferred.empty()) lookup_local(deferred.begin()->first);
            auto map = single_threaded_map<Object, Object>();
            for (auto& [name, item] : items) map.Insert(name.box(), item.get());
            return map.GetView();
        }

    winrt::Windows::Foundation::Collections::IIterator<winrt::Windows::Foundation::Collections::IKeyValuePair<ResourceDictionary::Object, ResourceDictionary::Object>> ResourceDictionary::First() { return GetView().First(); }
}
#endif

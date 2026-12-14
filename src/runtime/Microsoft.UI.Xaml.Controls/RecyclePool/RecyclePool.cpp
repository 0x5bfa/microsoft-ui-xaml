// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DataTemplate/DataTemplate.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RecyclePool/RecyclePool.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RecyclingElementFactory/RecyclingElementFactory.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SelectTemplateEventArgs/SelectTemplateEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    static Controls::Panel owner_panel(Xaml::UIElement const& owner)
    {
        auto panel = owner.try_as<Controls::Panel>();
        if (owner && !panel) throw hresult_error(E_FAIL, L"The pool owner must be a Panel.");
        return panel;
    }

    void RecyclePool::PutElementCore(Element const& element, hstring const& key, Element const& owner)
    {
        if (!element) throw hresult_invalid_argument();
        auto entry = std::make_unique<Entry>(tracking);
        entry->element.set(element);
        entry->panel = owner_panel(owner);
        pool[key].push_back(std::move(entry));
    }

    RecyclePool::Element RecyclePool::TryGetElementCore(hstring const& key, Element const& owner)
    {
        auto target = owner_panel(owner);
        auto group = pool.find(key);
        if (group == pool.end()) return nullptr;
        auto& entries = group->second;
        auto match = std::find_if(entries.begin(), entries.end(), [&](auto const& value)
        {
            auto original = value->panel.get();
            return !original || original == target;
        });
        if (match == entries.end()) match = std::prev(entries.end());
        auto entry = std::move(*match);
        entries.erase(match);
        if (entries.empty()) pool.erase(group);
        auto result = entry->element.get();
        if (auto previous = entry->panel.get(); previous && previous != target)
        {
            uint32_t index{};
            auto children = previous.Children();
            if (!children.IndexOf(result, index)) throw hresult_error(E_FAIL);
            children.RemoveAt(index);
        }
        return result;
    }

    Controls::RecyclePool RecyclingElementFactory::RecyclePool()
    {
        if (!pool.get()) pool.set(Controls::RecyclePool{});
        return pool.get();
    }

    RecyclingElementFactory::Map RecyclingElementFactory::Templates()
    {
        if (!templates.get()) templates.set(single_threaded_map<hstring, Xaml::DataTemplate>());
        return templates.get();
    }

    hstring RecyclingElementFactory::OnSelectTemplateKeyCore(Object const& data, Xaml::UIElement const& owner)
    {
        auto args = make<SelectTemplateEventArgs>(data, owner);
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::RecyclingElementFactory,
            Controls::SelectTemplateEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.RecyclingElementFactory.SelectTemplateKey",
            get_strong().as<Controls::RecyclingElementFactory>(), args);
        return args.TemplateKey();
    }

    Xaml::UIElement RecyclingElementFactory::GetElementCore(Xaml::ElementFactoryGetArgs const& args)
    {
        auto choices = Templates();
        auto key = choices.Size() == 1 ? choices.First().Current().Key() :
            overridable().OnSelectTemplateKeyCore(args.Data(), args.Parent());
        if (key.empty() || !choices.HasKey(key)) throw hresult_error(E_FAIL, L"Unknown template key.");
        auto parent = args.Parent().try_as<Controls::Panel>();
        auto child = RecyclePool().TryGetElement(key, parent);
        if (!child) child = choices.Lookup(key).LoadContent().as<Xaml::UIElement>();
        if (!child) throw hresult_error(E_FAIL);
        if (auto element = child.try_as<Xaml::FrameworkElement>()) element.DataContext(args.Data());
        std::erase_if(keys, [](auto const& pair) { return !pair.first.get(); });
        keys.emplace_back(child, key);
        return child;
    }

    void RecyclingElementFactory::RecycleElementCore(Xaml::ElementFactoryRecycleArgs const& args)
    {
        auto child = args.Element();
        auto match = std::find_if(keys.begin(), keys.end(), [&](auto const& pair) { return pair.first.get() == child; });
        if (match == keys.end()) throw hresult_invalid_argument();
        auto key = match->second;
        keys.erase(match);
        Xaml::implementation::DataTemplate::recycle(args);
        RecyclePool().PutElement(child, key, args.Parent().try_as<Controls::Panel>());
    }
}

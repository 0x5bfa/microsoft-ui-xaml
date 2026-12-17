// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/DataTemplate/DataTemplate.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RecyclePool/RecyclePool.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RecyclingElementFactory/RecyclingElementFactory.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RecyclePool/SelectTemplateEventArgs.h"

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

#define WINUI_XAML_RECYCLEPOOL
#include "xaml/Microsoft.UI.Xaml.Controls/RecyclingElementFactory/RecyclingElementFactory.cpp"
#undef WINUI_XAML_RECYCLEPOOL

    void RecyclePool::PutElement(Element const& element, hstring const& key, Element const& owner)
    {
        overridable().PutElementCore(element, key, owner);
    }

    RecyclePool::Element RecyclePool::TryGetElement(hstring const& key, Element const& owner)
    {
        return overridable().TryGetElementCore(key, owner);
    }
}

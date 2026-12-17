// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SHADOWRECEIVERS)
    weak_ref<UIElementWeakCollection::Element> UIElementWeakCollection::reference(Element const& item) const
    {
        if (!item) throw hresult_invalid_argument();
        for (auto const& caster : casters) check_receiver(item, caster.get());
        return make_weak(item);
    }

    void UIElementWeakCollection::add_caster(Element const& caster)
    {
        std::erase_if(casters, [](auto const& item) { return !item.get(); });
        casters.push_back(make_weak(caster));
    }

    void UIElementWeakCollection::remove_caster(Element const& caster) noexcept
    {
        std::erase_if(casters, [&](auto const& item)
        {
            auto owner = item.get();
            return !owner || owner == caster;
        });
    }
#else
#include "UIElementWeakCollection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    uint32_t UIElementWeakCollection::Size() { tracking.check_thread(); return uint32_t(items.size()); }

    UIElementWeakCollection::Element UIElementWeakCollection::GetAt(uint32_t index)
    {
            if (index >= Size()) throw hresult_out_of_bounds();
            return items[index].get();
        }

    bool UIElementWeakCollection::IndexOf(Element const& item, uint32_t& index) { return GetView().IndexOf(item, index); }

    uint32_t UIElementWeakCollection::GetMany(uint32_t start, array_view<Element> values) { return GetView().GetMany(start, values); }

    void UIElementWeakCollection::SetAt(uint32_t index, Element const& item)
    {
            if (index >= Size()) throw hresult_out_of_bounds();
            items[index] = reference(item);
        }

    void UIElementWeakCollection::InsertAt(uint32_t index, Element const& item)
    {
            if (index > Size()) throw hresult_out_of_bounds();
            items.insert(items.begin() + index, reference(item));
        }

    void UIElementWeakCollection::RemoveAt(uint32_t index)
    {
            if (index >= Size()) throw hresult_out_of_bounds();
            items.erase(items.begin() + index);
        }

    void UIElementWeakCollection::Append(Element const& item) { InsertAt(Size(), item); }

    void UIElementWeakCollection::RemoveAtEnd() { RemoveAt(Size() - 1); }

    void UIElementWeakCollection::Clear() { tracking.check_thread(); items.clear(); }

    void UIElementWeakCollection::ReplaceAll(array_view<Element const> values)
    {
            tracking.check_thread();
            List next;
            for (auto const& item : values) next.push_back(reference(item));
            items.swap(next);
        }

    winrt::Windows::Foundation::Collections::IVectorView<UIElementWeakCollection::Element> UIElementWeakCollection::GetView()
        {
            std::vector<Element> snapshot;
            snapshot.reserve(Size());
            for (auto const& item : items) snapshot.push_back(item.get());
            return single_threaded_vector<Element>(std::move(snapshot)).GetView();
        }

    winrt::Windows::Foundation::Collections::IIterator<UIElementWeakCollection::Element> UIElementWeakCollection::First() { return GetView().First(); }
}
#endif

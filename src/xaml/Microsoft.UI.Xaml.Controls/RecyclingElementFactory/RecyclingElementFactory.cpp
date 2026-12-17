// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_RECYCLEPOOL)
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
#else
#include "Controls.RecyclingElementFactory.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void RecyclingElementFactory::RecyclePool(Controls::RecyclePool const& value) { pool.set(value); }

    void RecyclingElementFactory::Templates(Map const& value) { templates.set(value); }
}
#endif

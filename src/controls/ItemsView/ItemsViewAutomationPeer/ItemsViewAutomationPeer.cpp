// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMSVIEWSELECTION)
    ItemsViewAutomationPeer::Object ItemsViewAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto view = Owner().try_as<Controls::ItemsView>();
        if (view && pattern == Pattern::Selection && view.SelectionMode() != Controls::ItemsViewSelectionMode::None)
            return get_strong().as<Automation::Provider::ISelectionProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    bool ItemsViewAutomationPeer::CanSelectMultiple()
    {
        using Mode = Controls::ItemsViewSelectionMode;
        auto view = Owner().try_as<Controls::ItemsView>();
        return view && (view.SelectionMode() == Mode::Multiple || view.SelectionMode() == Mode::Extended);
    }

    com_array<ItemsViewAutomationPeer::Provider> ItemsViewAutomationPeer::GetSelection()
    {
        std::vector<Provider> providers;
        if (auto view = Owner().try_as<Controls::ItemsView>())
        {
            auto impl = get_self<Controls::implementation::ItemsView>(view);
            if (auto repeater = impl->repeater())
                for (auto const& path : impl->model().SelectedIndices())
                    if (auto item = repeater.TryGetElement(path.GetAt(0)))
                        if (auto target = CreatePeerForElement(item)) providers.push_back(ProviderFromPeer(target));
        }
        return com_array<Provider>(providers);
    }
#else
#include "Automation.Peers.ItemsViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ItemsViewAutomationPeer::ItemsViewAutomationPeer(Controls::ItemsView const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    ItemsViewAutomationPeer::Type ItemsViewAutomationPeer::GetAutomationControlTypeCore() { return Type::List; }

    hstring ItemsViewAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.ItemsView"; }

    bool ItemsViewAutomationPeer::IsSelectionRequired() { return false; }
}
#endif

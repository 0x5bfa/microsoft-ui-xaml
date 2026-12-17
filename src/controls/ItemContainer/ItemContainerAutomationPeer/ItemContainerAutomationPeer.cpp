// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMCONTAINER)
    hstring ItemContainerAutomationPeer::child_name()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
        {
            if (auto value = item.Child().try_as<winrt::Windows::Foundation::IStringable>()) return value.ToString();
        }
        return {};
    }

    hstring ItemContainerAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty()) name = child_name();
        return name.empty() ? GetLocalizedControlTypeCore() : name;
    }

    hstring ItemContainerAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"ItemContainerDefaultControlName", L"ItemContainer");
    }

    ItemContainerAutomationPeer::Object ItemContainerAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
        {
            auto impl = get_self<ContainerImpl>(item);
            if (pattern == Pattern::SelectionItem && impl->can_select())
                return get_strong().as<Automation::Provider::ISelectionItemProvider>();
            if (pattern == Pattern::Invoke && impl->can_invoke())
                return get_strong().as<Automation::Provider::IInvokeProvider>();
        }
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    bool ItemContainerAutomationPeer::IsSelected()
    {
        auto item = Owner().try_as<Controls::ItemContainer>();
        return item && item.IsSelected();
    }

    ItemContainerAutomationPeer::Provider ItemContainerAutomationPeer::SelectionContainer()
    {
        auto item = Owner();
        if (!item) return nullptr;
        for (auto parent = Media::VisualTreeHelper::GetParent(item); parent; parent = Media::VisualTreeHelper::GetParent(parent))
        {
            if (auto element = parent.try_as<Xaml::UIElement>())
                if (auto target = CreatePeerForElement(element); target && target.try_as<Automation::Provider::ISelectionProvider>())
                    return ProviderFromPeer(target);
        }
        return nullptr;
    }

    void ItemContainerAutomationPeer::Select()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
            if (get_self<ContainerImpl>(item)->can_select()) item.IsSelected(true);
    }

    void ItemContainerAutomationPeer::RemoveFromSelection()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>()) item.IsSelected(false);
    }

    void ItemContainerAutomationPeer::Invoke()
    {
        if (auto item = Owner().try_as<Controls::ItemContainer>())
            if (auto impl = get_self<ContainerImpl>(item); impl->can_invoke())
                impl->invoke(Controls::ItemContainerInteractionTrigger::AutomationInvoke, nullptr);
    }
#else
#include "Automation.Peers.ItemContainerAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ItemContainerAutomationPeer::ItemContainerAutomationPeer(Controls::ItemContainer const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    ItemContainerAutomationPeer::Type ItemContainerAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    hstring ItemContainerAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.ItemContainer"; }

    void ItemContainerAutomationPeer::AddToSelection() { Select(); }
}
#endif

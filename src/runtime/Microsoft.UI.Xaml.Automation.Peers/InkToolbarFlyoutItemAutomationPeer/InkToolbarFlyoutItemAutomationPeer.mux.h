// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarFlyoutItem/InkToolbarFlyoutItem.mux.h"
#include "Automation.Peers.InkToolbarFlyoutItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarFlyoutItemAutomationPeer : generated::InkToolbarFlyoutItemAutomationPeerT<InkToolbarFlyoutItemAutomationPeer>
    {
        InkToolbarFlyoutItemAutomationPeer(Controls::InkToolbarFlyoutItem const& owner)
        {
            this->owner = owner;
        }

        // IAutomationPeerOverrides
        winrt::Windows::Foundation::IInspectable GetPatternCore(Automation::Peers::PatternInterface const& patternInterface) override
        {
            if (patternInterface == Automation::Peers::PatternInterface::Invoke)
            {
                return get_strong().as<Object>();
            }
            if (patternInterface == Automation::Peers::PatternInterface::SelectionItem)
            {
                if (auto owner = GetImpl())
                {
                    if (IsSelectionItem(owner))
                    {
                        return get_strong().as<Object>();
                    }
                }
            }
            return __super::GetPatternCore(patternInterface);
        }

        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override
        {
            return Automation::Peers::AutomationControlType::MenuItem;
        }

        hstring GetClassNameCore() override
        {
            // UWP returns the literal class name (not the fully-qualified name).
            return L"InkToolbarFlyoutItem";
        }

        hstring GetNameCore() override
        {
            if (auto owner = GetImpl())
            {
                return owner->TryGetTextContent();
            }
            return __super::GetNameCore();
        }

        // IInvokeProvider
        void Invoke()
        {
            if (auto owner = GetImpl())
            {
                owner->OnInvoked();
            }
        }

        // ISelectionItemProvider
        bool IsSelected()
        {
            if (auto owner = GetImpl())
            {
                return IsSelectionItem(owner) && owner->IsChecked();
            }
            return false;
        }

        Automation::Provider::IRawElementProviderSimple SelectionContainer()
        {
            // The flyout's StackPanel does not provide the Selection pattern.
            return nullptr;
        }

        void Select()
        {
            if (auto owner = GetSelectionItem())
            {
                if (!owner->IsChecked())
                {
                    owner->OnInvoked();
                }
            }
        }

        void AddToSelection()
        {
            if (auto owner = GetSelectionItem())
            {
                if (!owner->IsChecked())
                {
                    if (owner->IsAnySelectedInRadioGroup())
                    {
                        throw winrt::hresult_error(HRESULT(0x80131509));
                    }
                    owner->OnInvoked();
                }
            }
        }

        void RemoveFromSelection()
        {
            if (auto owner = GetSelectionItem())
            {
                if (owner->IsChecked())
                {
                    if (owner->RequiresSelectionInGroup())
                    {
                        throw winrt::hresult_error(HRESULT(0x80131509));
                    }
                    owner->OnInvoked();
                }
            }
        }

    private:
        static bool IsSelectionItem(com_ptr<Controls::implementation::InkToolbarFlyoutItem> const& owner)
        {
            return owner->Kind() == Controls::InkToolbarFlyoutItemKind::Radio
                || owner->Kind() == Controls::InkToolbarFlyoutItemKind::RadioCheck;
        }

        com_ptr<Controls::implementation::InkToolbarFlyoutItem> GetSelectionItem()
        {
            auto owner = GetImpl();
            if (owner)
            {
                if (!IsSelectionItem(owner))
                {
                    throw winrt::hresult_error(HRESULT(0x80131509));
                }
                if (!owner->IsEnabled())
                {
                    throw winrt::hresult_error(HRESULT(0x80040200));
                }
            }
            return owner;
        }

        com_ptr<Controls::implementation::InkToolbarFlyoutItem> GetImpl()
        {
            com_ptr<Controls::implementation::InkToolbarFlyoutItem> impl;
            if (auto item = Owner().try_as<Controls::InkToolbarFlyoutItem>())
            {
                impl = winrt::get_self<Controls::implementation::InkToolbarFlyoutItem>(item)->get_strong();
            }
            return impl;
        }
    };
}

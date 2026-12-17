// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.InkToolbarFlyoutItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    InkToolbarFlyoutItemAutomationPeer::InkToolbarFlyoutItemAutomationPeer(Controls::InkToolbarFlyoutItem const& owner)
    {
            this->owner = owner;
        }

    winrt::Windows::Foundation::IInspectable InkToolbarFlyoutItemAutomationPeer::GetPatternCore(Automation::Peers::PatternInterface const& patternInterface)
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

    Automation::Peers::AutomationControlType InkToolbarFlyoutItemAutomationPeer::GetAutomationControlTypeCore()
    {
            return Automation::Peers::AutomationControlType::MenuItem;
        }

    hstring InkToolbarFlyoutItemAutomationPeer::GetClassNameCore()
    {
            // UWP returns the literal class name (not the fully-qualified name).
            return L"InkToolbarFlyoutItem";
        }

    hstring InkToolbarFlyoutItemAutomationPeer::GetNameCore()
    {
            if (auto owner = GetImpl())
            {
                return owner->TryGetTextContent();
            }
            return __super::GetNameCore();
        }

    void InkToolbarFlyoutItemAutomationPeer::Invoke()
    {
            if (auto owner = GetImpl())
            {
                owner->OnInvoked();
            }
        }

    bool InkToolbarFlyoutItemAutomationPeer::IsSelected()
    {
            if (auto owner = GetImpl())
            {
                return IsSelectionItem(owner) && owner->IsChecked();
            }
            return false;
        }

    Automation::Provider::IRawElementProviderSimple InkToolbarFlyoutItemAutomationPeer::SelectionContainer()
    {
            // The flyout's StackPanel does not provide the Selection pattern.
            return nullptr;
        }

    void InkToolbarFlyoutItemAutomationPeer::Select()
    {
            if (auto owner = GetSelectionItem())
            {
                if (!owner->IsChecked())
                {
                    owner->OnInvoked();
                }
            }
        }

    void InkToolbarFlyoutItemAutomationPeer::AddToSelection()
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

    void InkToolbarFlyoutItemAutomationPeer::RemoveFromSelection()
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

    bool InkToolbarFlyoutItemAutomationPeer::IsSelectionItem(com_ptr<Controls::implementation::InkToolbarFlyoutItem> const& owner)
    {
            return owner->Kind() == Controls::InkToolbarFlyoutItemKind::Radio
                || owner->Kind() == Controls::InkToolbarFlyoutItemKind::RadioCheck;
        }

    com_ptr<Controls::implementation::InkToolbarFlyoutItem> InkToolbarFlyoutItemAutomationPeer::GetSelectionItem()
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

    com_ptr<Controls::implementation::InkToolbarFlyoutItem> InkToolbarFlyoutItemAutomationPeer::GetImpl()
    {
            com_ptr<Controls::implementation::InkToolbarFlyoutItem> impl;
            if (auto item = Owner().try_as<Controls::InkToolbarFlyoutItem>())
            {
                impl = winrt::get_self<Controls::implementation::InkToolbarFlyoutItem>(item)->get_strong();
            }
            return impl;
        }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarFlyoutItem : generated::InkToolbarFlyoutItemT<InkToolbarFlyoutItem>
    {
        enum class RelativeItem
        {
            Next,
            Previous,
            RadioGroupNext,
            RadioGroupPrevious
        };

        InkToolbarFlyoutItem() { initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarFlyoutItem>()))); }

        // IFrameworkElementOverrides / IUIElementOverrides
        void OnApplyTemplate() override;
        Automation::Peers::AutomationPeer OnCreateAutomationPeer() override;
        // DependencyObject property-changed hook (IsChecked drives radio-group + Checked/Unchecked events).
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        // IInkToolbarFlyoutItemInternal (plain impl methods in the lift).
        bool ConfigureItemEvents(Controls::Primitives::ButtonBase const& parentButton);
        void SetRadioGroupName(winrt::hstring const& radioGroupName);
        winrt::hstring TryGetTextContent();

        void UpdateStates(bool useTransitions);
        void UpdateVisualStatesForAllItems();
        Controls::InkToolbarFlyoutItem GetFirstVisibleItemInGroup();
        bool IsAnySelectedInRadioGroup();
        // True for an item in a group where one item must stay selected (Radio items, and the eraser modes).
        bool RequiresSelectionInGroup();

        Controls::InkToolbarFlyoutItem GetRelativeItem(
            RelativeItem relative,
            Controls::InkToolbarFlyoutItem const& anchor,
            bool shouldWrapAround);

        // Called by InkToolbarFlyoutItemAutomationPeer (default operations for narrator/touch).
        void OnInvoked();

        // Cross-item access (UWP read m_radioGroupName via static_cast; lift uses get_self + this getter).
        winrt::hstring RadioGroupName() const { return m_radioGroupName; }

    private:
        // Event handlers.
        void OnItemClick(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnItemPointerEntered(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnItemPointerExited(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnItemPointerPressed(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnItemPointerReleased(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnItemKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args);
        void OnItemKeyUp(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args);

        void OnIsCheckedChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        void ItemAction();
        bool ToggleCheckedState();
        void GoToState(wchar_t const* stateString, bool useTransitions);

        void ForAllInFlyout(std::function<bool(Controls::InkToolbarFlyoutItem const& item)> function);
        void ForAllInGroup(Controls::InkToolbarFlyoutItem const& anchor, std::function<bool(Controls::InkToolbarFlyoutItem const& item)> function);
        void ForAllOthersInGroup(Controls::InkToolbarFlyoutItem const& anchor, std::function<bool(Controls::InkToolbarFlyoutItem const& item)> function);

        winrt::hstring m_radioGroupName;
        winrt::weak_ref<Controls::Primitives::ButtonBase> m_parentButton;

        winrt::event_token m_clickRegistrationToken{};

        winrt::Windows::Foundation::IInspectable m_itemPointerEnteredEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_itemPointerExitedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_itemPointerPressedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_itemPointerReleasedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_itemKeyDownEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_itemKeyUpEventHandler{ nullptr };
    };
}

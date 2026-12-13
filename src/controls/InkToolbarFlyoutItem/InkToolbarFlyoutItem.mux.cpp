// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/InkToolbarFlyoutItem/InkToolbarFlyoutItem.mux.h"
#include "runtime/InkToolbarFlyoutItemAutomationPeer/InkToolbarFlyoutItemAutomationPeer.mux.h"
#include "controls/InkToolbar/InkToolbar.mux.h"
#include "controls/InkToolbarToolButton/InkToolbarToolButton.mux.h"
#include "controls/InkToolbarMenuButton/InkToolbarMenuButton.mux.h"
#include "controls/InkToolbarEraserButton/InkToolbarEraserButton.mux.h"
#include "controls/InkToolbarStencilButton/InkToolbarStencilButton.mux.h"
#include "runtime/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Automation::Peers::AutomationPeer InkToolbarFlyoutItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::InkToolbarFlyoutItemAutomationPeer(self().as<Controls::InkToolbarFlyoutItem>());
    }

    // Repeated opens update the parent while keeping one set of handlers per item.
    bool InkToolbarFlyoutItem::ConfigureItemEvents(Controls::Primitives::ButtonBase const& parentButton)
    {
        m_parentButton = winrt::make_weak(parentButton);
        if (m_clickRegistrationToken) return false;

        auto self = this->self();

        // Click.
        if (auto buttonBase = this->self().try_as<Controls::Primitives::ButtonBase>())
        {
            m_clickRegistrationToken = buttonBase.Click(
                Xaml::RoutedEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemClick(s, e); }));
        }

        // Keyboard events (handledEventsToo = true).
        m_itemKeyDownEventHandler = winrt::box_value(Xaml::Input::KeyEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::KeyRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemKeyDown(s, e); }));
        self.AddHandler(Xaml::UIElement::KeyDownEvent(), m_itemKeyDownEventHandler, true);
        m_itemKeyUpEventHandler = winrt::box_value(Xaml::Input::KeyEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::KeyRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemKeyUp(s, e); }));
        self.AddHandler(Xaml::UIElement::KeyUpEvent(), m_itemKeyUpEventHandler, true);

        // Pointer events (handledEventsToo = true).
        m_itemPointerEnteredEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemPointerEntered(s, e); }));
        self.AddHandler(Xaml::UIElement::PointerEnteredEvent(), m_itemPointerEnteredEventHandler, true);
        m_itemPointerExitedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemPointerExited(s, e); }));
        self.AddHandler(Xaml::UIElement::PointerExitedEvent(), m_itemPointerExitedEventHandler, true);
        m_itemPointerPressedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemPointerPressed(s, e); }));
        self.AddHandler(Xaml::UIElement::PointerPressedEvent(), m_itemPointerPressedEventHandler, true);
        m_itemPointerReleasedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnItemPointerReleased(s, e); }));
        self.AddHandler(Xaml::UIElement::PointerReleasedEvent(), m_itemPointerReleasedEventHandler, true);
        return true;
    }

    void InkToolbarFlyoutItem::SetRadioGroupName(winrt::hstring const& radioGroupName)
    {
        m_radioGroupName = radioGroupName;
    }

    // Returns the content text.
    winrt::hstring InkToolbarFlyoutItem::TryGetTextContent()
    {
        auto contentControl = this->self().try_as<Controls::ContentControl>();
        if (!contentControl)
        {
            return {};
        }

        auto content = contentControl.Content();
        if (!content)
        {
            return {};
        }

        if (auto contentAsPanel = content.try_as<Controls::Panel>())
        {
            // Composite item: find the item name text block (child index 1).
            auto children = contentAsPanel.Children();
            if (children && children.Size() > 1)
            {
                if (auto buttonNameAsTextBlock = children.GetAt(1).try_as<Controls::TextBlock>())
                {
                    return buttonNameAsTextBlock.Text();
                }
            }
            return {};
        }

        // Regular item with plain text content.
        return winrt::unbox_value_or<winrt::hstring>(content, L"");
    }

    void InkToolbarFlyoutItem::OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        if (args.Property() == Controls::InkToolbarFlyoutItem::IsCheckedProperty())
        {
            OnIsCheckedChanged(args);
        }

    }

    void InkToolbarFlyoutItem::OnApplyTemplate()
    {
        UpdateStates(false);
    }

    // Click and UI Automation both dispatch to the current parent after updating selection.
    void InkToolbarFlyoutItem::OnInvoked()
    {
        ItemAction();
        UpdateStates(false);

        auto parent = m_parentButton.get();
        if (!parent)
        {
            return;
        }

        if (auto toolButton = parent.try_as<Controls::InkToolbarToolButton>())
        {
            if (parent.try_as<Controls::InkToolbarEraserButton>())
            {
                if (auto inkToolbar = winrt::get_self<InkToolbarToolButton>(toolButton)->GetParentInkToolbar())
                {
                    winrt::get_self<InkToolbar>(inkToolbar)->OnEraserL3ItemsClicked(this->self().as<Controls::InkToolbarFlyoutItem>(), nullptr);
                }
            }
        }
        else if (auto menuButton = parent.try_as<Controls::InkToolbarMenuButton>())
        {
            if (parent.try_as<Controls::InkToolbarStencilButton>())
            {
                if (auto inkToolbar = winrt::get_self<InkToolbarMenuButton>(menuButton)->GetParentInkToolbar())
                {
                    winrt::get_self<InkToolbar>(inkToolbar)->OnStencilL3ItemsClicked(this->self().as<Controls::InkToolbarFlyoutItem>(), nullptr);
                }
            }
        }
    }

    void InkToolbarFlyoutItem::OnItemClick(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
        OnInvoked();
    }

    void InkToolbarFlyoutItem::OnItemPointerEntered(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UpdateStates(false);
        args.Handled(true);
    }

    void InkToolbarFlyoutItem::OnItemPointerExited(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UpdateStates(false);
        args.Handled(true);
    }

    void InkToolbarFlyoutItem::OnItemPointerPressed(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UpdateStates(false);
        args.Handled(true);
    }

    void InkToolbarFlyoutItem::OnItemPointerReleased(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UpdateStates(false);
        args.Handled(true);
    }

    void InkToolbarFlyoutItem::OnItemKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        auto key = args.Key();

        Controls::InkToolbarFlyoutItem itemToFocus{ nullptr };
        bool isHandled = false;

        switch (key)
        {
        case winrt::Windows::System::VirtualKey::Enter:
        case winrt::Windows::System::VirtualKey::Space:
            // Enter and Space are ignored because a Click event is sent by ButtonBase on KeyUp.
            break;

        case winrt::Windows::System::VirtualKey::Down:
        case winrt::Windows::System::VirtualKey::Right:
            itemToFocus = GetRelativeItem(RelativeItem::Next, this->self().as<Controls::InkToolbarFlyoutItem>(), true);
            isHandled = true;
            break;

        case winrt::Windows::System::VirtualKey::Up:
        case winrt::Windows::System::VirtualKey::Left:
            itemToFocus = GetRelativeItem(RelativeItem::Previous, this->self().as<Controls::InkToolbarFlyoutItem>(), true);
            isHandled = true;
            break;

        default:
            break;
        }

        if (itemToFocus)
        {
            if (auto itemAsControl = itemToFocus.try_as<Controls::Control>())
            {
                if (itemAsControl.IsEnabled())
                {
                    itemAsControl.Focus(Xaml::FocusState::Programmatic);
                }
            }
        }

        UpdateStates(false);
        args.Handled(isHandled);
    }

    void InkToolbarFlyoutItem::OnItemKeyUp(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
        UpdateStates(false);
    }

    // React to a 'Click'-like action.
    void InkToolbarFlyoutItem::ItemAction()
    {
        switch (Kind())
        {
        case Controls::InkToolbarFlyoutItemKind::Simple:
            // Simple item; not setting the checked state.
            break;

        case Controls::InkToolbarFlyoutItemKind::Check:
            ToggleCheckedState();
            break;

        case Controls::InkToolbarFlyoutItemKind::Radio:
            IsChecked(true);
            ForAllOthersInGroup(this->self().as<Controls::InkToolbarFlyoutItem>(), [](Controls::InkToolbarFlyoutItem const& item)
            {
                item.IsChecked(false);
                return true;
            });
            break;

        case Controls::InkToolbarFlyoutItemKind::RadioCheck:
            if (ToggleCheckedState())
            {
                ForAllOthersInGroup(this->self().as<Controls::InkToolbarFlyoutItem>(), [](Controls::InkToolbarFlyoutItem const& item)
                {
                    item.IsChecked(false);
                    return true;
                });
            }
            break;

        default:
            throw winrt::hresult_invalid_argument(L"Unknown InkToolbarFlyoutItemKind");
        }
    }

    // Find the relative item in the same flyout. Return the anchor itself if none is found.
    Controls::InkToolbarFlyoutItem InkToolbarFlyoutItem::GetRelativeItem(
        RelativeItem relative,
        Controls::InkToolbarFlyoutItem const& anchor,
        bool shouldWrapAround)
    {
        std::vector<Controls::InkToolbarFlyoutItem> items;
        ForAllInFlyout([&](Controls::InkToolbarFlyoutItem const& item)
        {
            items.push_back(item);
            return true;
        });

        Controls::InkToolbarFlyoutItem relativeItem = anchor;

        if (items.size() > 1)
        {
            auto found = std::find(items.cbegin(), items.cend(), anchor);
            if (items.cend() != found)
            {
                size_t foundIndex = found - items.cbegin();

                switch (relative)
                {
                case RelativeItem::Next:
                    if (foundIndex < (items.size() - 1))
                    {
                        relativeItem = items[foundIndex + 1];
                    }
                    else
                    {
                        relativeItem = shouldWrapAround ? items.front() : items.back();
                    }
                    break;

                case RelativeItem::Previous:
                    if (foundIndex > 0)
                    {
                        relativeItem = items[foundIndex - 1];
                    }
                    else
                    {
                        relativeItem = shouldWrapAround ? items.back() : items.front();
                    }
                    break;

                case RelativeItem::RadioGroupNext:
                case RelativeItem::RadioGroupPrevious:
                {
                    auto anchorRadioGroupName = winrt::get_self<InkToolbarFlyoutItem>(anchor)->RadioGroupName();
                    auto anchorKind = anchor.Kind();

                    for (unsigned i = 0; i < items.size(); ++i)
                    {
                        int searchIndex = 0;
                        Controls::InkToolbarFlyoutItem targetItem{ nullptr };

                        if (RelativeItem::RadioGroupNext == relative)
                        {
                            searchIndex = static_cast<int>(foundIndex) + static_cast<int>(i) + 1;
                            if (searchIndex <= static_cast<int>(items.size() - 1))
                            {
                                targetItem = items[searchIndex];
                            }
                            else if (shouldWrapAround)
                            {
                                targetItem = items[searchIndex % items.size()];
                            }
                            else
                            {
                                targetItem = anchor;
                                break;
                            }
                        }
                        else
                        {
                            searchIndex = static_cast<int>(foundIndex) - static_cast<int>(i) - 1;
                            if (searchIndex >= 0)
                            {
                                targetItem = items[searchIndex];
                            }
                            else if (shouldWrapAround)
                            {
                                targetItem = items[(searchIndex + items.size()) % items.size()];
                            }
                            else
                            {
                                targetItem = anchor;
                                break;
                            }
                        }

                        if (targetItem.Kind() != anchorKind)
                        {
                            // Not the same kind of items, continue searching.
                            continue;
                        }

                        auto targetRadioGroupName = winrt::get_self<InkToolbarFlyoutItem>(targetItem)->RadioGroupName();
                        if (anchorRadioGroupName == targetRadioGroupName)
                        {
                            // Found an item in the same radio group; return it if visible.
                            if (targetItem.as<Xaml::UIElement>().Visibility() == Xaml::Visibility::Visible)
                            {
                                relativeItem = targetItem;
                                break;
                            }
                        }
                    }
                    break;
                }

                default:
                    break;
                }
            }
        }

        return relativeItem;
    }

    void InkToolbarFlyoutItem::OnIsCheckedChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        bool oldValue = winrt::unbox_value_or<bool>(args.OldValue(), false);
        bool newValue = winrt::unbox_value_or<bool>(args.NewValue(), false);

        if (newValue == oldValue)
        {
            return;
        }

        UpdateStates(false);
        auto kind = Kind();
        bool isSelectionItem = kind == Controls::InkToolbarFlyoutItemKind::Radio || kind == Controls::InkToolbarFlyoutItemKind::RadioCheck;

        // Ensure other items in the radio group are unchecked when checked programmatically.
        if (newValue && isSelectionItem)
        {
            ForAllOthersInGroup(this->self().as<Controls::InkToolbarFlyoutItem>(), [](Controls::InkToolbarFlyoutItem const& item)
            {
                item.IsChecked(false);
                return true;
            });
        }

        if (isSelectionItem)
        {
            if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(this->self().as<Controls::InkToolbarFlyoutItem>()))
            {
                if (Automation::Peers::AutomationPeer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
                {
                    peer.RaisePropertyChangedEvent(
                        Automation::SelectionItemPatternIdentifiers::IsSelectedProperty(),
                        winrt::box_value(oldValue),
                        winrt::box_value(newValue));
                }

                auto selectionEvent = newValue
                    ? Automation::Peers::AutomationEvents::SelectionItemPatternOnElementSelected
                    : Automation::Peers::AutomationEvents::SelectionItemPatternOnElementRemovedFromSelection;
                if (Automation::Peers::AutomationPeer::ListenerExists(selectionEvent))
                {
                    peer.RaiseAutomationEvent(selectionEvent);
                }
            }
        }

        if (newValue)
        {
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbarFlyoutItem, Object>>(
            L"Microsoft.UI.Xaml.Controls.InkToolbarFlyoutItem.Checked", self().as<Controls::InkToolbarFlyoutItem>(), nullptr);
        }
        else
        {
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbarFlyoutItem, Object>>(
            L"Microsoft.UI.Xaml.Controls.InkToolbarFlyoutItem.Unchecked", self().as<Controls::InkToolbarFlyoutItem>(), nullptr);
        }
    }

    // Loop through all flyout items in the flyout. The function returns bool to indicate whether to continue.
    void InkToolbarFlyoutItem::ForAllInFlyout(std::function<bool(Controls::InkToolbarFlyoutItem const& item)> function)
    {
        auto parentButton = m_parentButton.get();
        if (!parentButton)
        {
            return;
        }

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(parentButton, flyoutContent))
        {
            for (auto const& element : node(flyoutContent).children())
            {
                if (auto child = element.try_as<Controls::InkToolbarFlyoutItem>())
                {
                    if (!function(child))
                    {
                        break;
                    }
                }
            }
        }
    }

    // Loop through all flyout items from the same radio group in the same flyout.
    void InkToolbarFlyoutItem::ForAllInGroup(
        Controls::InkToolbarFlyoutItem const& anchor,
        std::function<bool(Controls::InkToolbarFlyoutItem const& item)> function)
    {
        ForAllInFlyout([&](Controls::InkToolbarFlyoutItem const& child)
        {
            bool shouldContinue = true;

            if (anchor == child)
            {
                shouldContinue = function(child);
            }
            else
            {
                // Radio group names are per item kind; different kinds are different groups.
                if (anchor.Kind() != child.Kind())
                {
                    return shouldContinue;
                }

                auto anchorRadioGroupName = winrt::get_self<InkToolbarFlyoutItem>(anchor)->RadioGroupName();
                auto childRadioGroupName = winrt::get_self<InkToolbarFlyoutItem>(child)->RadioGroupName();

                if (anchorRadioGroupName == childRadioGroupName)
                {
                    shouldContinue = function(child);
                }
            }

            return shouldContinue;
        });
    }

    // Loop through all items from the same radio group except the anchor itself.
    void InkToolbarFlyoutItem::ForAllOthersInGroup(
        Controls::InkToolbarFlyoutItem const& anchor,
        std::function<bool(Controls::InkToolbarFlyoutItem const& item)> function)
    {
        ForAllInGroup(this->self().as<Controls::InkToolbarFlyoutItem>(), [&](Controls::InkToolbarFlyoutItem const& child)
        {
            bool shouldContinue = true;
            if (child != anchor)
            {
                shouldContinue = function(child);
            }
            return shouldContinue;
        });
    }

    // Toggles the Checked state; returns the new state.
    bool InkToolbarFlyoutItem::ToggleCheckedState()
    {
        bool newCheckedState = !IsChecked();
        IsChecked(newCheckedState);
        UpdateStates(false);
        return newCheckedState;
    }

    void InkToolbarFlyoutItem::GoToState(wchar_t const* stateString, bool useTransitions)
    {
        UNREFERENCED_PARAMETER(useTransitions);
        // UWP hardcodes useTransitions=false in the underlying GoToState call; mirror that.
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarFlyoutItem>(), stateString, false);
    }

    // Update the visual state of the item. We listen to all events that trigger a state change and update.
    void InkToolbarFlyoutItem::UpdateStates(bool useTransitions)
    {
        bool isEnabled = IsEnabled();
        bool isPressed = IsPressed();
        bool isPointerOver = IsPointerOver();
        bool isChecked = IsChecked();

        if (isChecked)
        {
            if (!isEnabled) { GoToState(L"CheckedDisabled", useTransitions); }
            else if (isPressed) { GoToState(L"CheckedPressed", useTransitions); }
            else if (isPointerOver) { GoToState(L"CheckedPointerOver", useTransitions); }
            else { GoToState(L"Checked", useTransitions); }
        }
        else
        {
            if (!isEnabled) { GoToState(L"Disabled", useTransitions); }
            else if (isPressed) { GoToState(L"Pressed", useTransitions); }
            else if (isPointerOver) { GoToState(L"PointerOver", useTransitions); }
            else { GoToState(L"Normal", useTransitions); }
        }
    }

    void InkToolbarFlyoutItem::UpdateVisualStatesForAllItems()
    {
        ForAllInFlyout([&](Controls::InkToolbarFlyoutItem const& child)
        {
            winrt::get_self<InkToolbarFlyoutItem>(child)->UpdateStates(false);
            return true;
        });
    }

    // Returns the first visible item in the same radio group.
    Controls::InkToolbarFlyoutItem InkToolbarFlyoutItem::GetFirstVisibleItemInGroup()
    {
        Controls::InkToolbarFlyoutItem item{ nullptr };
        ForAllInGroup(this->self().as<Controls::InkToolbarFlyoutItem>(), [&](Controls::InkToolbarFlyoutItem const& child)
        {
            if (child.as<Xaml::UIElement>().Visibility() == Xaml::Visibility::Collapsed)
            {
                return true;   // Continue.
            }
            item = child;
            return false;
        });
        return item;
    }

    bool InkToolbarFlyoutItem::RequiresSelectionInGroup()
    {
        if (Kind() == Controls::InkToolbarFlyoutItemKind::Radio)
        {
            return true;
        }

        // The eraser modes are RadioCheck items, but the eraser always has a mode.
        auto parent = m_parentButton.get();
        return Kind() == Controls::InkToolbarFlyoutItemKind::RadioCheck && parent && parent.try_as<Controls::InkToolbarEraserButton>();
    }

    bool InkToolbarFlyoutItem::IsAnySelectedInRadioGroup()
    {
        bool isAnySelected = false;
        auto kind = Kind();

        if (kind == Controls::InkToolbarFlyoutItemKind::Radio || kind == Controls::InkToolbarFlyoutItemKind::RadioCheck)
        {
            ForAllInGroup(this->self().as<Controls::InkToolbarFlyoutItem>(), [&isAnySelected](Controls::InkToolbarFlyoutItem const& child)
            {
                if (child.IsChecked())
                {
                    isAnySelected = true;
                }
                // Don't continue once a selected item is found.
                return !isAnySelected;
            });
        }

        return isAnySelected;
    }

    void InkToolbarFlyoutItem::replaced(Property const& key, Object const& old, Object const& value)
    {
        Primitives::implementation::ButtonBase::replaced(key, old, value);
        if (key.owner == L"Microsoft.UI.Xaml.Controls.InkToolbarFlyoutItem")
            OnPropertyChanged(make<Xaml::implementation::DependencyPropertyChangedEventArgs>(
                ::mux::runtime::property(key), old, value));
    }
}

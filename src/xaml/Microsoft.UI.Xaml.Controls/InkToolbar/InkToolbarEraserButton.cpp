// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarEraserButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonManager.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonFlyout.h"
#include "xaml/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        constexpr wchar_t STROKEERASER_ITEM_NAME[] = L"StrokeEraser";
        constexpr wchar_t SMALLERASER_ITEM_NAME[] = L"SmallEraser";
        constexpr wchar_t LARGEERASER_ITEM_NAME[] = L"LargeEraser";
        constexpr wchar_t CLEARALL_ITEM_NAME[] = L"ClearAll";
        constexpr wchar_t ERASER_RADIOGROUPNAME[] = L"Erasers";

    }

    void InkToolbarEraserButton::OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto property = args.Property();

        if (property == Controls::InkToolbarEraserButton::IsClearAllVisibleProperty())
        {
            OnL3ItemsVisibilitiesChanged();
        }
        else
        {
            InkToolbarToolButton::OnPropertyChanged(args);
        }
    }

    void InkToolbarEraserButton::OnApplyTemplateCore()
    {
        // Build the eraser L3 flyout content in code and set it on the attached flyout (created empty in
        // the InkToolbarToolButton ctor). The named items (StrokeEraser/SmallEraser/LargeEraser/ClearAll)
        // are what SetupL3 / FindChild wire up to the eraser Checked handling and radio group.
        if (auto flyoutBase = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarEraserButton>()))
        {
            if (auto flyout = flyoutBase.try_as<Controls::Flyout>())
            {
                Controls::StackPanel panel{};
                panel.Name(L"InkToolbarEraserButtonFlyoutContent");
                panel.Margin(Xaml::ThicknessHelper::FromLengths(0, 1, 0, 1));
                panel.Children().Append(MakeFlyoutItem(STROKEERASER_ITEM_NAME, L"InkToolbarStrokeEraser", Controls::InkToolbarFlyoutItemKind::RadioCheck, L"\uF128", L"InkToolbarStrokeEraserLabel"));
                panel.Children().Append(MakeFlyoutItem(SMALLERASER_ITEM_NAME, L"InkToolbarSmallEraser", Controls::InkToolbarFlyoutItemKind::RadioCheck, L"\uF129", L"InkToolbarSmallEraserLabel"));
                panel.Children().Append(MakeFlyoutItem(LARGEERASER_ITEM_NAME, L"InkToolbarLargeEraser", Controls::InkToolbarFlyoutItemKind::RadioCheck, L"\uF12A", L"InkToolbarLargeEraserLabel"));
                panel.Children().Append(MakeFlyoutItem(CLEARALL_ITEM_NAME, L"InkToolbarClearAll", Controls::InkToolbarFlyoutItemKind::Simple, L"\uE74D", L"InkToolbarClearAllLabel"));
                flyout.Content(panel);
            }
        }

        // Open L3 on access-key invocation when the eraser is checked and has an L3 to show.
        if (m_accessKeyInvokedToken) AccessKeyInvoked(m_accessKeyInvokedToken);
        m_accessKeyInvokedToken = AccessKeyInvoked(
            winrt::Windows::Foundation::TypedEventHandler<Xaml::UIElement, Xaml::Input::AccessKeyInvokedEventArgs>(
                [weak = get_weak()](Xaml::UIElement const& s, Xaml::Input::AccessKeyInvokedEventArgs const& e) { if (auto live = weak.get()) live->OnAccessKeyInvoked(s, e); }));
    }

    // Set up flyout items in the eraser flyout and hook up to the Checked events.
    void InkToolbarEraserButton::SetupL3(wchar_t const* itemName)
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            auto itemAsControl = FindFlyoutControl(flyoutContent, itemName);
            if (!itemAsControl)
            {
                ink::Log(E_UNEXPECTED, L"SetupL3: eraser L3 item is missing");
                throw winrt::hresult_error(E_UNEXPECTED, L"SetupL3: eraser L3 item is missing.");
            }

            auto item = itemAsControl.try_as<Controls::InkToolbarFlyoutItem>();
            if (!item)
            {
                ink::Log(E_UNEXPECTED, L"SetupL3: eraser L3 item is not an InkToolbarFlyoutItem");
                throw winrt::hresult_error(E_UNEXPECTED, L"SetupL3: eraser L3 item is not an InkToolbarFlyoutItem.");
            }

            auto itemImpl = winrt::get_self<InkToolbarFlyoutItem>(item);
            // Set the eraser button as parent of the flyout items and the radio group name.
            if (!itemImpl->ConfigureItemEvents(thisAsButtonBase)) return;
            itemImpl->SetRadioGroupName(ERASER_RADIOGROUPNAME);

            // Listen to the Checked event to update the eraser type.
            item.Checked(
                winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbarFlyoutItem, winrt::Windows::Foundation::IInspectable>(
                    [weak = get_weak()](Controls::InkToolbarFlyoutItem const& s, winrt::Windows::Foundation::IInspectable const& e) { if (auto live = weak.get()) live->OnEraserItemChecked(s, e); }));
        }
    }

    // Called when the selected eraser changes.
    void InkToolbarEraserButton::OnSelectedEraserChanged(EraserKind oldValue, EraserKind newValue)
    {
        if (newValue == oldValue)
        {
            return;
        }

        // Make sure the item(s) are visible for the new EraserKind.
        switch (newValue)
        {
        case EraserKind::Stroke:
            // Only show the stroke eraser if there are other items in the flyout.
            if (ArePrecisionErasersVisible() || IsClearAllVisible())
            {
                IsStrokeEraserVisible(true);
            }
            else
            {
                IsStrokeEraserVisible(false);
            }
            break;

        case EraserKind::PrecisionSmall:
        case EraserKind::PrecisionLarge:
            // The two precision erasers are always shown/hidden together.
            ArePrecisionErasersVisible(true);
            break;

        default:
            throw winrt::hresult_invalid_argument(L"Unexpected eraser kind");
        }

        SetL3EraserItemCheck(newValue, true);
    }

    // Called when any L3 item visibility changes: update the extension glyph.
    void InkToolbarEraserButton::OnL3ItemsVisibilitiesChanged()
    {
        // The extension glyph is only meaningful once this button has been realized as a ToggleButton and
        // is checked. A visibility property can change before the button is fully realized (immediately
        // after construction, or in a bare test host with no visual tree), so guard the cast: an
        // unrealized button is treated as unchecked rather than dereferencing a null interface.
        bool shouldShowExtensionGlyph = false;
        if (auto self = this->self().try_as<Controls::InkToolbarToolButton>())
        {
            shouldShowExtensionGlyph = ShouldShowL3() && InkToolbar::IsButtonChecked(self);
        }
        IsExtensionGlyphShown(shouldShowExtensionGlyph);
    }

    // Update EraserKind when an eraser item is checked.
    void InkToolbarEraserButton::OnEraserItemChecked(Controls::InkToolbarFlyoutItem const& sender, winrt::Windows::Foundation::IInspectable const& arg)
    {
        UNREFERENCED_PARAMETER(arg);

        auto name = sender.as<Xaml::FrameworkElement>().Name();
        if (name == STROKEERASER_ITEM_NAME)
        {
            SelectedEraser(EraserKind::Stroke);
        }
        else if (name == SMALLERASER_ITEM_NAME)
        {
            SelectedEraser(EraserKind::PrecisionSmall);
        }
        else if (name == LARGEERASER_ITEM_NAME)
        {
            SelectedEraser(EraserKind::PrecisionLarge);
        }
    }

    wchar_t const* InkToolbarEraserButton::EraserKindToEraserItemName(EraserKind kind)
    {
        switch (kind)
        {
        case EraserKind::Stroke: return STROKEERASER_ITEM_NAME;
        case EraserKind::PrecisionSmall: return SMALLERASER_ITEM_NAME;
        case EraserKind::PrecisionLarge: return LARGEERASER_ITEM_NAME;
        default:
            throw winrt::hresult_invalid_argument(L"Unexpected eraser kind");
        }
    }

    InkToolbarEraserButton::EraserKind InkToolbarEraserButton::EraserItemNameToEraserKind(std::wstring_view name)
    {
        if (name == STROKEERASER_ITEM_NAME) { return EraserKind::Stroke; }
        if (name == SMALLERASER_ITEM_NAME) { return EraserKind::PrecisionSmall; }
        if (name == LARGEERASER_ITEM_NAME) { return EraserKind::PrecisionLarge; }
        throw winrt::hresult_error(E_UNEXPECTED, L"Item name doesn't match an eraser kind");
    }

    void InkToolbarEraserButton::SetL3EraserItemCheck(EraserKind kind, bool check)
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            auto itemAsControl = FindFlyoutControl(flyoutContent, EraserKindToEraserItemName(kind));
            if (!itemAsControl)
            {
                return;   // Some eraser L3 items are missing (template not present yet).
            }

            auto item = itemAsControl.as<Controls::InkToolbarFlyoutItem>();
            if (itemAsControl.Visibility() == Xaml::Visibility::Collapsed)
            {
                // Try to set the first visible item in the group.
                if (auto firstItem = winrt::get_self<InkToolbarFlyoutItem>(item)->GetFirstVisibleItemInGroup())
                {
                    firstItem.IsChecked(check);
                }
            }
            else
            {
                item.IsChecked(check);
            }
        }
    }

    bool InkToolbarEraserButton::ShouldShowL3()
    {
        return IsStrokeEraserVisible() || ArePrecisionErasersVisible() || IsClearAllVisible();
    }

    bool InkToolbarEraserButton::GetIsItemVisible(EraserFlyoutItemKind kind)
    {
        switch (kind)
        {
        case EraserFlyoutItemKind::StrokeEraser: return IsStrokeEraserVisible();
        case EraserFlyoutItemKind::PrecisionSmallEraser:
        case EraserFlyoutItemKind::PrecisionLargeEraser: return ArePrecisionErasersVisible();
        case EraserFlyoutItemKind::ClearAll: return IsClearAllVisible();
        default:
            throw winrt::hresult_invalid_argument(L"Unexpected EraserFlyoutItemKind");
        }
    }

    // Hook up the Click event to the item if not hooked up already, and show/hide based on visibility.
    void InkToolbarEraserButton::ConfigureFlyoutItem(Xaml::DependencyObject const& flyoutContent, EraserFlyoutItemKind kind)
    {
        wchar_t const* itemName = nullptr;
        switch (kind)
        {
        case EraserFlyoutItemKind::StrokeEraser: itemName = STROKEERASER_ITEM_NAME; break;
        case EraserFlyoutItemKind::PrecisionSmallEraser: itemName = SMALLERASER_ITEM_NAME; break;
        case EraserFlyoutItemKind::PrecisionLargeEraser: itemName = LARGEERASER_ITEM_NAME; break;
        case EraserFlyoutItemKind::ClearAll: itemName = CLEARALL_ITEM_NAME; break;
        default:
            throw winrt::hresult_invalid_argument(L"Unexpected EraserFlyoutItemKind");
        }

        auto itemAsControl = FindFlyoutControl(flyoutContent, itemName);
        if (!itemAsControl)
        {
            return;   // Item missing (template not present yet).
        }

        SetupL3(itemName);

        bool showItem = GetIsItemVisible(kind);
        Xaml::Visibility visibility = Xaml::Visibility::Collapsed;
        if (showItem)
        {
            if (kind == EraserFlyoutItemKind::StrokeEraser)
            {
                // Don't show stroke eraser if the precision erasers are hidden.
                if (ArePrecisionErasersVisible())
                {
                    visibility = Xaml::Visibility::Visible;
                }
            }
            else
            {
                visibility = Xaml::Visibility::Visible;
            }
        }
        itemAsControl.Visibility(visibility);
    }

    // Called when the eraser L3 opens: hook the Click event once, and show/hide items per visibility.
    void InkToolbarEraserButton::PrepareFlyout()
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            ConfigureFlyoutItem(flyoutContent, EraserFlyoutItemKind::StrokeEraser);
            ConfigureFlyoutItem(flyoutContent, EraserFlyoutItemKind::PrecisionSmallEraser);
            ConfigureFlyoutItem(flyoutContent, EraserFlyoutItemKind::PrecisionLargeEraser);
            ConfigureFlyoutItem(flyoutContent, EraserFlyoutItemKind::ClearAll);
            UpdateEraserFlyoutItemsSetInfo(flyoutContent);
        }
    }

    // Give the visible eraser modes their position and size within the set. Clear all is an action, not a
    // mode, so it is not part of the set.
    void InkToolbarEraserButton::UpdateEraserFlyoutItemsSetInfo(Xaml::DependencyObject const& flyoutContent)
    {
        wchar_t const* const modeNames[] = { STROKEERASER_ITEM_NAME, SMALLERASER_ITEM_NAME, LARGEERASER_ITEM_NAME };

        int size = 0;
        for (auto name : modeNames)
        {
            if (auto item = FindFlyoutControl(flyoutContent, name); item && item.Visibility() == Xaml::Visibility::Visible)
            {
                ++size;
            }
        }

        int position = 0;
        for (auto name : modeNames)
        {
            if (auto item = FindFlyoutControl(flyoutContent, name))
            {
                bool isVisible = item.Visibility() == Xaml::Visibility::Visible;
                Automation::AutomationProperties::SetPositionInSet(item, isVisible ? ++position : 0);
                Automation::AutomationProperties::SetSizeOfSet(item, isVisible ? size : 0);
            }
        }
    }

    // Refresh the flyout item visuals.
    void InkToolbarEraserButton::UpdateFlyoutItemVisuals()
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            auto items = node(flyoutContent).children();
            if (auto child = items.empty() ? nullptr : items.front())
            {
                if (auto item = child.try_as<Controls::InkToolbarFlyoutItem>())
                {
                    winrt::get_self<InkToolbarFlyoutItem>(item)->UpdateVisualStatesForAllItems();
                }
            }
        }
    }

    void InkToolbarEraserButton::SetFocusToSelectedEraser(Xaml::FocusState focusState)
    {
        auto kind = SelectedEraser();
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            auto itemAsControl = FindFlyoutControl(flyoutContent, EraserKindToEraserItemName(kind));
            if (!itemAsControl)
            {
                return;
            }
            if (itemAsControl.Visibility() == Xaml::Visibility::Visible)
            {
                itemAsControl.Focus(focusState);
            }
        }
    }

    void InkToolbarEraserButton::AdvanceEraserSelection(bool forward)
    {
        auto kind = SelectedEraser();
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            auto itemAsControl = FindFlyoutControl(flyoutContent, EraserKindToEraserItemName(kind));
            if (!itemAsControl)
            {
                return;
            }

            auto item = itemAsControl.as<Controls::InkToolbarFlyoutItem>();
            auto relative = forward
                ? InkToolbarFlyoutItem::RelativeItem::RadioGroupNext
                : InkToolbarFlyoutItem::RelativeItem::RadioGroupPrevious;

            auto targetItem = winrt::get_self<InkToolbarFlyoutItem>(item)->GetRelativeItem(relative, item, false);
            if (targetItem)
            {
                auto targetName = targetItem.as<Xaml::FrameworkElement>().Name();
                SelectedEraser(EraserItemNameToEraserKind(targetName));
                targetItem.as<Controls::Control>().Focus(Xaml::FocusState::Keyboard);
            }
        }
    }

    void InkToolbarEraserButton::OnAccessKeyInvoked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::AccessKeyInvokedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);

        if (auto self = this->self().try_as<Controls::InkToolbarToolButton>())
        {
            if (ShouldShowL3() && InkToolbar::IsButtonChecked(self))
            {
                InkToolbarToolButton::OpenL3();
            }
        }
    }

    void InkToolbarEraserButton::replaced(Property const& key, Object const& old, Object const& value)
    {
        InkToolbarToolButton::replaced(key, old, value);
        if (key.owner == L"Microsoft.UI.Xaml.Controls.InkToolbarEraserButton")
            OnPropertyChanged(make<Xaml::implementation::DependencyPropertyChangedEventArgs>(
                ::mux::runtime::property(key), old, value));
    }

    bool InkToolbarEraserButton::DefaultIsClearAllVisible() { return true; }

    InkToolbarEraserButton::InkToolbarEraserButton()
    {
        SetToolKind(Controls::InkToolbarTool::Eraser);
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarEraserButton>())));
    }

    winrt::hstring InkToolbarEraserButton::GetLocalizedToolName()
    {
        return ink::String(L"InkToolbarEraserButtonName");
    }

    winrt::hstring InkToolbarEraserButton::GetFlyoutName()
    {
        return ink::String(L"InkToolbarEraserFlyoutName");
    }

    InkToolbarEraserButton::EraserKind InkToolbarEraserButton::SelectedEraser() const noexcept { return m_selectedEraser; }

    void InkToolbarEraserButton::SelectedEraser(EraserKind value)
    {
        if (m_selectedEraser == value) { return; }
        auto oldValue = m_selectedEraser;
        m_selectedEraser = value;
        OnSelectedEraserChanged(oldValue, value);
    }

    bool InkToolbarEraserButton::IsStrokeEraserVisible() const noexcept { return m_isStrokeEraserVisible; }

    void InkToolbarEraserButton::IsStrokeEraserVisible(bool value)
    {
        if (m_isStrokeEraserVisible == value) { return; }
        m_isStrokeEraserVisible = value;
        OnL3ItemsVisibilitiesChanged();
    }

    bool InkToolbarEraserButton::ArePrecisionErasersVisible() const noexcept { return m_arePrecisionErasersVisible; }

    void InkToolbarEraserButton::ArePrecisionErasersVisible(bool value)
    {
        if (m_arePrecisionErasersVisible == value) { return; }
        m_arePrecisionErasersVisible = value;
        OnL3ItemsVisibilitiesChanged();
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarStencilButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonManager.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonFlyout.h"
#include "xaml/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        constexpr wchar_t STENCIL_RADIOGROUPNAME[] = L"Stencils";
        constexpr wchar_t STENCIL_RULERITEMNAME[] = L"StencilRuler";
        constexpr wchar_t STENCIL_PROTRACTORITEMNAME[] = L"StencilProtractor";
        constexpr wchar_t RULER_ICON[] = L"\uECC6";
        constexpr wchar_t PROTRACTOR_ICON[] = L"\uF0B4";
    }

    void InkToolbarStencilButton::OnApplyTemplateCore()
    {
        // Is<Stencil>ItemVisible takes precedence over SelectedStencil at template time (see UWP comment):
        // if the developer hides the ruler, keep only the protractor rather than re-adding the ruler.
        bool isRulerVisible = IsRulerItemVisible();
        bool isProtractorVisible = IsProtractorItemVisible();

        if (!(isRulerVisible || isProtractorVisible))
        {
            throw winrt::hresult_error(E_UNEXPECTED, L"Neither stencil is visible; the stencil button shouldn't be populated");
        }

        winrt::hstring icon;
        switch (SelectedStencil())
        {
        case Controls::InkToolbarStencilKind::Ruler:
            if (isRulerVisible)
            {
                icon = RULER_ICON;
            }
            else if (isProtractorVisible)
            {
                SelectedStencil(Controls::InkToolbarStencilKind::Protractor);
                icon = PROTRACTOR_ICON;
            }
            break;

        case Controls::InkToolbarStencilKind::Protractor:
            if (isProtractorVisible)
            {
                icon = PROTRACTOR_ICON;
            }
            else if (isRulerVisible)
            {
                SelectedStencil(Controls::InkToolbarStencilKind::Ruler);
                icon = RULER_ICON;
            }
            break;

        default:
            throw winrt::hresult_invalid_argument(L"Invalid InkToolbarStencilKind");
        }

        if (!icon.empty())
        {
            if (auto content = GetTemplateChild(L"Content").try_as<Controls::TextBlock>())
            {
                content.Text(icon);
            }
            if (auto checkedContent = GetTemplateChild(L"CheckedContent").try_as<Controls::TextBlock>())
            {
                checkedContent.Text(icon);
            }
        }

        // Build the stencil L3 flyout content in code and set it on the attached flyout (created empty in
        // the InkToolbarMenuButton ctor). The named items (StencilRuler/StencilProtractor) are what
        // SetupL3 / FindChild wire up to the stencil Checked handling and radio group.
        if (auto flyoutBase = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarStencilButton>()))
        {
            if (auto flyout = flyoutBase.try_as<Controls::Flyout>())
            {
                Controls::StackPanel panel{};
                panel.Name(L"InkToolbarStencilButtonFlyoutContent");
                panel.Margin(Xaml::ThicknessHelper::FromLengths(0, 1, 0, 1));
                panel.Children().Append(MakeFlyoutItem(STENCIL_RULERITEMNAME, L"InkToolbarStencilRuler", Controls::InkToolbarFlyoutItemKind::RadioCheck, RULER_ICON, L"InkToolbarStencilRulerName"));
                panel.Children().Append(MakeFlyoutItem(STENCIL_PROTRACTORITEMNAME, L"InkToolbarStencilProtractor", Controls::InkToolbarFlyoutItemKind::RadioCheck, PROTRACTOR_ICON, L"InkToolbarStencilProtractorName"));
                flyout.Content(panel);
                UpdateStencilFlyoutItems();
            }
        }
    }

    void InkToolbarStencilButton::OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto property = args.Property();

        if (property == Controls::InkToolbarStencilButton::RulerProperty()
            || property == Controls::InkToolbarStencilButton::ProtractorProperty())
        {
            // No-op.
        }
        else if (property == Controls::InkToolbarStencilButton::IsRulerItemVisibleProperty()
            || property == Controls::InkToolbarStencilButton::IsProtractorItemVisibleProperty())
        {
            OnL3ItemsVisibilitiesChanged();
        }
        else if (property == Controls::InkToolbarStencilButton::SelectedStencilProperty())
        {
            OnSelectedStencilChanged(args);
        }
        else
        {
            InkToolbarMenuButton::OnPropertyChanged(args);
        }
    }

    void InkToolbarStencilButton::OnL3ItemsVisibilitiesChanged()
    {
        UpdateStencilFlyoutItems();

        // The extension glyph is only meaningful once this button has been realized as a ToggleButton and
        // is checked. A visibility property can change before the button is fully realized (immediately
        // after construction, or in a bare test host with no visual tree), so guard the cast: an
        // unrealized button is treated as unchecked rather than dereferencing a null interface.
        bool shouldShowExtensionGlyph = false;
        if (auto self = this->self().try_as<Controls::InkToolbarMenuButton>())
        {
            shouldShowExtensionGlyph =
                (NumberOfStencils() > 1) &&
                (InkToolbar::IsButtonChecked(self) == InkToolbarMenuButtonCheckedState::Checked);
        }

        IsExtensionGlyphShown(shouldShowExtensionGlyph);

        InkToolbarMenuButton::UpdateMenuButtonToolTip();
    }

    void InkToolbarStencilButton::UpdateStencilFlyoutItems()
    {
        if (auto flyoutBase = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarStencilButton>()))
        {
            if (auto flyout = flyoutBase.try_as<Controls::Flyout>())
            {
                int position = 0;
                int size = static_cast<int>(NumberOfStencils());
                for (auto kind : { Controls::InkToolbarStencilKind::Ruler, Controls::InkToolbarStencilKind::Protractor })
                {
                    auto itemName = kind == Controls::InkToolbarStencilKind::Ruler ? STENCIL_RULERITEMNAME : STENCIL_PROTRACTORITEMNAME;
                    if (auto item = FindFlyoutControl(flyout.Content(), itemName))
                    {
                        bool isVisible = GetIsItemVisible(kind);
                        item.Visibility(isVisible ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
                        Automation::AutomationProperties::SetPositionInSet(item, isVisible ? ++position : 0);
                        Automation::AutomationProperties::SetSizeOfSet(item, isVisible ? size : 0);
                    }
                }
            }
        }
    }

    void InkToolbarStencilButton::OnSelectedStencilChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto oldKind = winrt::unbox_value_or<Controls::InkToolbarStencilKind>(args.OldValue(), Controls::InkToolbarStencilKind::Ruler);
        auto newKind = winrt::unbox_value_or<Controls::InkToolbarStencilKind>(args.NewValue(), Controls::InkToolbarStencilKind::Ruler);

        if (oldKind == newKind)
        {
            return;
        }

        // Hide the old stencil (if visible), uncheck it, and uncheck the button if nothing remains selected.
        bool oldVisible = false;
        switch (oldKind)
        {
        case Controls::InkToolbarStencilKind::Ruler:
            if (auto ruler = Ruler())
            {
                oldVisible = ruler.IsVisible();
                if (oldVisible) { ruler.IsVisible(false); }
            }
            break;
        case Controls::InkToolbarStencilKind::Protractor:
            if (auto protractor = Protractor())
            {
                oldVisible = protractor.IsVisible();
                if (oldVisible) { protractor.IsVisible(false); }
            }
            break;
        default:
            return;
        }

        if (oldVisible)
        {
            SetL3StencilItemCheck(oldKind, false);
            if (!IsAnyStencilSelected())
            {
                // Guard the cast: this can run before the button is realized as a ToggleButton, in which
                // case there is no checked state to clear (matches UWP's guaranteed-non-null QueryInterface).
                if (auto self = this->self().try_as<Controls::InkToolbarMenuButton>())
                {
                    InkToolbar::SetButtonCheck(self, InkToolbarMenuButtonCheckedState::Unchecked);
                }
            }
        }

        // Make sure the corresponding L3 item of the new stencil is shown.
        switch (newKind)
        {
        case Controls::InkToolbarStencilKind::Ruler:
            IsRulerItemVisible(true);
            break;
        case Controls::InkToolbarStencilKind::Protractor:
            IsProtractorItemVisible(true);
            break;
        default:
            return;
        }

        UpdateIcon(newKind);
        InkToolbarMenuButton::UpdateMenuButtonToolTip();
    }

    winrt::hstring InkToolbarStencilButton::GetLocalizedToolName()
    {
        // UWP StencilButton::GetLocalizedToolName: name reflects the currently selected stencil.
        // Called during templating; a missing resource must fall back to empty rather than throw out of it.
        try
        {
            switch (SelectedStencil())
            {
            case Controls::InkToolbarStencilKind::Ruler:
                return ink::String(L"InkToolbarStencilRulerName");
            case Controls::InkToolbarStencilKind::Protractor:
                return ink::String(L"InkToolbarStencilProtractorName");
            default:
                return {};
            }
        }
        catch (winrt::hresult_error const&)
        {
            return {};
        }
    }

    winrt::hstring InkToolbarStencilButton::GetFlyoutName()
    {
        try
        {
            return ink::String(L"InkToolbarStencilFlyoutName");
        }
        catch (winrt::hresult_error const&)
        {
            return {};
        }
    }

    winrt::hstring InkToolbarStencilButton::GetPersistentToolName()
    {
        // The button's purpose is "Measuring tools" regardless of which stencil is selected.
        try
        {
            return ink::String(L"InkToolbarStencilButtonName");
        }
        catch (winrt::hresult_error const&)
        {
            return {};
        }
    }

    unsigned InkToolbarStencilButton::NumberOfStencils()
    {
        return (IsRulerItemVisible() ? 1u : 0u) + (IsProtractorItemVisible() ? 1u : 0u);
    }

    bool InkToolbarStencilButton::IsAnyStencilSelected()
    {
        auto stencilAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(stencilAsButtonBase, flyoutContent))
        {
            auto stencilItemAsControl = FindFlyoutControl(flyoutContent, STENCIL_RULERITEMNAME);
            if (!stencilItemAsControl)
            {
                return false;
            }
            if (auto item = stencilItemAsControl.try_as<Controls::InkToolbarFlyoutItem>())
            {
                return winrt::get_self<InkToolbarFlyoutItem>(item)->IsAnySelectedInRadioGroup();
            }
        }
        return false;
    }

    void InkToolbarStencilButton::SetupL3(wchar_t const* itemName)
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            auto itemAsControl = FindFlyoutControl(flyoutContent, itemName);
            if (!itemAsControl)
            {
                ink::Log(E_UNEXPECTED, L"SetupL3: stencil L3 item missing");
                throw winrt::hresult_error(E_UNEXPECTED, L"SetupL3: stencil L3 item missing.");
            }

            if (auto item = itemAsControl.try_as<Controls::InkToolbarFlyoutItem>())
            {
                auto itemImpl = winrt::get_self<InkToolbarFlyoutItem>(item);
                itemImpl->ConfigureItemEvents(thisAsButtonBase);
                itemImpl->SetRadioGroupName(STENCIL_RADIOGROUPNAME);
            }
        }
    }

    void InkToolbarStencilButton::SetL3StencilItemCheck(Controls::InkToolbarStencilKind stencilKind, bool check)
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            wchar_t const* itemName = nullptr;
            switch (stencilKind)
            {
            case Controls::InkToolbarStencilKind::Ruler: itemName = STENCIL_RULERITEMNAME; break;
            case Controls::InkToolbarStencilKind::Protractor: itemName = STENCIL_PROTRACTORITEMNAME; break;
            default: return;
            }

            auto itemAsControl = FindFlyoutControl(flyoutContent, itemName);
            if (!itemAsControl)
            {
                return;
            }
            if (auto item = itemAsControl.try_as<Controls::InkToolbarFlyoutItem>())
            {
                item.IsChecked(check);
            }
        }
    }

    void InkToolbarStencilButton::SetAllStencilItemsCheck(bool check)
    {
        SetL3StencilItemCheck(Controls::InkToolbarStencilKind::Ruler, check);
        SetL3StencilItemCheck(Controls::InkToolbarStencilKind::Protractor, check);
    }

    bool InkToolbarStencilButton::GetIsItemVisible(Controls::InkToolbarStencilKind kind)
    {
        switch (kind)
        {
        case Controls::InkToolbarStencilKind::Ruler: return IsRulerItemVisible();
        case Controls::InkToolbarStencilKind::Protractor: return IsProtractorItemVisible();
        default:
            throw winrt::hresult_invalid_argument(L"Unexpected stencil kind");
        }
    }

    void InkToolbarStencilButton::ConfigureFlyoutItem(Xaml::DependencyObject const& flyoutContent, Controls::InkToolbarStencilKind kind)
    {
        wchar_t const* itemName = nullptr;
        switch (kind)
        {
        case Controls::InkToolbarStencilKind::Ruler: itemName = STENCIL_RULERITEMNAME; break;
        case Controls::InkToolbarStencilKind::Protractor: itemName = STENCIL_PROTRACTORITEMNAME; break;
        default:
            throw winrt::hresult_invalid_argument(L"Unexpected stencil kind");
        }

        auto itemAsControl = FindFlyoutControl(flyoutContent, itemName);
        if (!itemAsControl)
        {
            return;
        }

        SetupL3(itemName);
    }

    void InkToolbarStencilButton::PrepareFlyout()
    {
        auto thisAsButtonBase = this->self().try_as<Controls::Primitives::ButtonBase>();

        Xaml::UIElement flyoutContent{ nullptr };
        if (InkButtonManager::GetL3Content(thisAsButtonBase, flyoutContent))
        {
            ConfigureFlyoutItem(flyoutContent, Controls::InkToolbarStencilKind::Ruler);
            ConfigureFlyoutItem(flyoutContent, Controls::InkToolbarStencilKind::Protractor);
            UpdateStencilFlyoutItems();
        }
    }

    void InkToolbarStencilButton::UpdateIcon(Controls::InkToolbarStencilKind kind)
    {
        wchar_t const* icon = nullptr;
        switch (kind)
        {
        case Controls::InkToolbarStencilKind::Ruler: icon = RULER_ICON; break;
        case Controls::InkToolbarStencilKind::Protractor: icon = PROTRACTOR_ICON; break;
        default: return;
        }

        if (auto content = GetTemplateChild(L"Content").try_as<Controls::TextBlock>())
        {
            content.Text(icon);
        }
        if (auto checkedContent = GetTemplateChild(L"CheckedContent").try_as<Controls::TextBlock>())
        {
            checkedContent.Text(icon);
        }
    }

    void InkToolbarStencilButton::replaced(Property const& key, Object const& old, Object const& value)
    {
        InkToolbarMenuButton::replaced(key, old, value);
        if (key.owner == L"Microsoft.UI.Xaml.Controls.InkToolbarStencilButton")
            OnPropertyChanged(make<Xaml::implementation::DependencyPropertyChangedEventArgs>(
                ::mux::runtime::property(key), old, value));
    }

    bool InkToolbarStencilButton::DefaultIsRulerItemVisible() { return true; }

    bool InkToolbarStencilButton::DefaultIsProtractorItemVisible() { return true; }

    InkToolbarStencilButton::InkToolbarStencilButton()
    {
        SetMenuKind(Controls::InkToolbarMenuKind::Stencil);
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarStencilButton>())));
    }

    bool InkToolbarStencilButton::HasL3() { return NumberOfStencils() > 1 && InkToolbarMenuButton::HasL3(); }
}

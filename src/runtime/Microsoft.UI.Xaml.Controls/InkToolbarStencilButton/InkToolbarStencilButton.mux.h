// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarStencilButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarStencilButton : generated::InkToolbarStencilButtonT<InkToolbarStencilButton>
    {
        static bool DefaultIsRulerItemVisible() { return true; }
        static bool DefaultIsProtractorItemVisible() { return true; }
        InkToolbarStencilButton()
        {
            SetMenuKind(Controls::InkToolbarMenuKind::Stencil);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarStencilButton>())));
        }

        // NOTE: Ruler / Protractor / SelectedStencil / IsRulerItemVisible / IsProtractorItemVisible are generated
        // DEPENDENCY PROPERTIES (inherited from InkToolbarStencilButtonProperties). The container sets Ruler/
        // Protractor from the target InkPresenter. The manual shadowing members were removed. The stencil flyout
        // content comes from the XAML template "InkToolbarStencilButtonFlyoutContentTemplate" (named items
        // StencilRuler/StencilProtractor) - until that template is ported, FindChild returns null and the

        // Runs from the base InkToolbarMenuButton::OnApplyTemplate via the OnApplyTemplateCore hook.
        void OnApplyTemplateCore() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        void SetL3StencilItemCheck(Controls::InkToolbarStencilKind stencilKind, bool check);
        void SetAllStencilItemsCheck(bool check);
        unsigned NumberOfStencils();
        bool HasL3() override { return NumberOfStencils() > 1 && InkToolbarMenuButton::HasL3(); }
        bool IsAnyStencilSelected();
        void PrepareFlyout();
        void UpdateIcon(Controls::InkToolbarStencilKind kind);

    protected:
        // IMenuButtonDerived override hooks (localized names are lift resource gaps -> empty).
        winrt::hstring GetLocalizedToolName() override;
        winrt::hstring GetFlyoutName() override;
        winrt::hstring GetPersistentToolName() override;

    private:
        void OnL3ItemsVisibilitiesChanged();
        void UpdateStencilFlyoutItems();
        void OnSelectedStencilChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void SetupL3(wchar_t const* itemName);
        bool GetIsItemVisible(Controls::InkToolbarStencilKind kind);
        void ConfigureFlyoutItem(Xaml::DependencyObject const& flyoutContent, Controls::InkToolbarStencilKind kind);

    };
}

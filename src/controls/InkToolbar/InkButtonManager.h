// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbar;

    // Manages buttons: those added to the InkToolbar's Children collection, and any that are
    // auto-populated. Tracks buttons, provides query services over the collection, and manages pointer
    // and keyboard interactions with the buttons.
    class InkButtonManager
    {
    public:
        InkButtonManager(winrt::weak_ref<InkToolbar> const& inkToolbar);
        ~InkButtonManager();

        static bool GetL3Content(
            Controls::Primitives::ButtonBase const& button,
            Xaml::UIElement& returnValue);

        bool AddButton(Xaml::UIElement const& child);
        void RemoveButton(Xaml::UIElement const& child);

        // Returns buttons that were added.
        std::vector<Xaml::UIElement> AutoPopulate(Controls::InkToolbarInitialControls autoPopulate);

        std::vector<Controls::InkToolbarPenButton> GetSystemPenButtons() const;
        std::vector<Controls::InkToolbarCustomPenButton> GetCustomPenButtons() const;
        std::vector<Controls::InkToolbarPenButton> GetAllPenButtons() const;
        std::vector<Controls::InkToolbarCustomToolButton> GetCustomToolButtons() const;
        std::vector<Controls::InkToolbarCustomToggleButton> GetCustomToggleButtons() const;
        Controls::InkToolbarEraserButton GetEraserButton() const;
        Controls::InkToolbarRulerButton GetRulerButton() const;
        Controls::InkToolbarStencilButton GetStencilButton() const;

        Controls::InkToolbarPenButton GetFirstPenButton() const;
        Controls::InkToolbarPenButton GetLastPenButton() const;

        enum class RelativeButton
        {
            First,
            Last,
            Next,
            Previous
        };

        Controls::InkToolbarToolButton GetRelativeButton(
            RelativeButton relative,
            Controls::InkToolbarToolButton const& relativeTo) const;
        Controls::InkToolbarToolButton GetFirstToolButton() const;
        Controls::InkToolbarToolButton GetLastToolButton() const;

        Controls::InkToolbarToolButton GetToolButton(Controls::InkToolbarTool tool) const;
        Controls::InkToolbarToggleButton GetToggleButton(Controls::InkToolbarToggle toggle) const;
        Controls::InkToolbarMenuButton GetMenuButton(Controls::InkToolbarMenuKind menu) const;

        unsigned PenCount() const;
        unsigned ToolCount() const;
        unsigned MenuCount() const;
        bool IsOneOfOurs(Xaml::UIElement const& child) const;

        void ForEachButton(std::function<void(Xaml::UIElement const&)> function) const;
        void ForEachToolButton(std::function<void(Controls::InkToolbarToolButton const&)> function) const;
        void ForEachToggleButton(std::function<void(Controls::InkToolbarToggleButton const&)> function) const;
        void ForEachMenuButton(std::function<void(Controls::InkToolbarMenuButton const&)> function) const;

        // Button gesture / routed-event handlers (public so they can be wired as delegates).
        void OnButtonRightTapped(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::RightTappedRoutedEventArgs const& args);
        void OnButtonDoubleTapped(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::DoubleTappedRoutedEventArgs const& args);
        void OnButtonHolding(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::HoldingRoutedEventArgs const& args);
        void OnButtonKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args);
        void OnButtonChecked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnButtonUnchecked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnButtonIndeterminate(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnButtonClick(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);

    private:
        winrt::weak_ref<InkToolbar> m_inkToolbar;

        // Shared routed events (from UIElement statics) used to add/remove class handlers.
        Xaml::RoutedEvent m_buttonRightTappedEvent{ nullptr };
        Xaml::RoutedEvent m_buttonDoubleTappedEvent{ nullptr };
        Xaml::RoutedEvent m_buttonHoldingEvent{ nullptr };
        Xaml::RoutedEvent m_buttonKeyDownEvent{ nullptr };

        // Handler delegates (stored so we can AddHandler/RemoveHandler with the same instance).
        winrt::Windows::Foundation::IInspectable m_buttonRightTappedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_buttonDoubleTappedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_buttonHoldingEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_buttonKeyDownEventHandler{ nullptr };
        Xaml::RoutedEventHandler m_buttonCheckedHandler{ nullptr };
        Xaml::RoutedEventHandler m_buttonUncheckedHandler{ nullptr };
        Xaml::RoutedEventHandler m_buttonIndeterminateHandler{ nullptr };
        Xaml::RoutedEventHandler m_buttonClickHandler{ nullptr };

        struct ManagedButtonEventTokens
        {
            winrt::event_token CheckedRegistrationToken{};
            winrt::event_token UncheckedRegistrationToken{};
            winrt::event_token IndeterminateRegistrationToken{};
            winrt::event_token ClickRegistrationToken{};
        };

        ManagedButtonEventTokens m_ballpointPenButtonEventTokens;
        winrt::weak_ref<Xaml::UIElement> m_ballpointPenButton;

        ManagedButtonEventTokens m_pencilButtonEventTokens;
        winrt::weak_ref<Xaml::UIElement> m_pencilButton;

        ManagedButtonEventTokens m_highlighterButtonEventTokens;
        winrt::weak_ref<Xaml::UIElement> m_highlighterButton;

        ManagedButtonEventTokens m_eraserButtonEventTokens;
        winrt::weak_ref<Xaml::UIElement> m_eraserButton;

        ManagedButtonEventTokens m_rulerButtonEventTokens;
        winrt::weak_ref<Xaml::UIElement> m_rulerButton;

        ManagedButtonEventTokens m_stencilButtonEventTokens;
        winrt::weak_ref<Xaml::UIElement> m_stencilButton;

        std::vector<ManagedButtonEventTokens> m_customPenButtonsEventTokens;
        std::vector<winrt::weak_ref<Xaml::UIElement>> m_customPenButtons;

        std::vector<ManagedButtonEventTokens> m_customToolButtonsEventTokens;
        std::vector<winrt::weak_ref<Xaml::UIElement>> m_customToolButtons;

        std::vector<ManagedButtonEventTokens> m_customToggleButtonsEventTokens;
        std::vector<winrt::weak_ref<Xaml::UIElement>> m_customToggleButtons;

        Controls::InkToolbar ReferenceInkToolbar() const;

        void AutoPopulateSystemPens(std::vector<Xaml::UIElement>& added);
        void AutoPopulateEraser(std::vector<Xaml::UIElement>& added);
        void AutoPopulateRuler(std::vector<Xaml::UIElement>& added);
        void AutoPopulateStencil(std::vector<Xaml::UIElement>& added);

        void AddHandlers(Xaml::UIElement const& button, ManagedButtonEventTokens* managed);
        void RemoveHandlers(ManagedButtonEventTokens* button, Xaml::UIElement const& safeButton);

        void ClearCustomButtons(
            std::vector<ManagedButtonEventTokens>& eventTokens,
            std::vector<winrt::weak_ref<Xaml::UIElement>>& trackerVector);

        void ButtonAction(winrt::Windows::Foundation::IInspectable const& sender, bool isNormalActivation);
        void DispatchButtonCheckStateChanged(winrt::Windows::Foundation::IInspectable const& sender, bool check);
    };
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonManager.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarBallpointPenButton/InkToolbarBallpointPenButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarPencilButton/InkToolbarPencilButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarHighlighterButton/InkToolbarHighlighterButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarEraserButton/InkToolbarEraserButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarRulerButton/InkToolbarRulerButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarStencilButton/InkToolbarStencilButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarMenuButton/InkToolbarMenuButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarToggleButton/InkToolbarToggleButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarToolButton/InkToolbarToolButton.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkButtonManager::InkButtonManager(winrt::weak_ref<InkToolbar> const& inkToolbar) : m_inkToolbar(inkToolbar)
    {
        m_buttonRightTappedEventHandler = Xaml::Input::RightTappedEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::RightTappedRoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonRightTapped(s, e); });
        m_buttonDoubleTappedEventHandler = Xaml::Input::DoubleTappedEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::DoubleTappedRoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonDoubleTapped(s, e); });
        m_buttonHoldingEventHandler = Xaml::Input::HoldingEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::HoldingRoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonHolding(s, e); });
        m_buttonKeyDownEventHandler = Xaml::Input::KeyEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::KeyRoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonKeyDown(s, e); });

        m_buttonCheckedHandler = Xaml::RoutedEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonChecked(s, e); });
        m_buttonUncheckedHandler = Xaml::RoutedEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonUnchecked(s, e); });
        m_buttonIndeterminateHandler = Xaml::RoutedEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonIndeterminate(s, e); });
        m_buttonClickHandler = Xaml::RoutedEventHandler(
            [weak = m_inkToolbar](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->m_buttonManager->OnButtonClick(s, e); });
    }

    InkButtonManager::~InkButtonManager()
    {
        try
        {
            if (auto safeButton = m_ballpointPenButton.get())
            {
                RemoveHandlers(&m_ballpointPenButtonEventTokens, safeButton);
                m_ballpointPenButton = nullptr;
            }
            if (auto safeButton = m_pencilButton.get())
            {
                RemoveHandlers(&m_pencilButtonEventTokens, safeButton);
                m_pencilButton = nullptr;
            }
            if (auto safeButton = m_highlighterButton.get())
            {
                RemoveHandlers(&m_highlighterButtonEventTokens, safeButton);
                m_highlighterButton = nullptr;
            }
            // Deviation from UWP: the UWP ~InkButtonManager omits the eraser here. The eraser's handlers capture
            // the InkButtonManager, so we also remove them to avoid a dangling class handler during teardown.
            if (auto safeButton = m_eraserButton.get())
            {
                RemoveHandlers(&m_eraserButtonEventTokens, safeButton);
                m_eraserButton = nullptr;
            }
            if (auto safeButton = m_rulerButton.get())
            {
                RemoveHandlers(&m_rulerButtonEventTokens, safeButton);
                m_rulerButton = nullptr;
            }
            if (auto safeButton = m_stencilButton.get())
            {
                RemoveHandlers(&m_stencilButtonEventTokens, safeButton);
                m_stencilButton = nullptr;
            }

            ClearCustomButtons(m_customPenButtonsEventTokens, m_customPenButtons);
            ClearCustomButtons(m_customToolButtonsEventTokens, m_customToolButtons);
            ClearCustomButtons(m_customToggleButtonsEventTokens, m_customToggleButtons);
        }
        catch (...)
        {
        }
    }

    // If the button content is plain text, put the localized string as the content. If the button is
    // composite, put the string to the button name textblock.
    // LIFT DELTA: per-button localized resource strings are not exposed to the lift (no FindStringResource
    // equivalent); this is the same localization gap tracked for ColorNames/tooltips. Structure preserved;

    // The button has an L3 if there's a flyout with content. Return that content if it exists.
    bool InkButtonManager::GetL3Content(
        Controls::Primitives::ButtonBase const& button,
        Xaml::UIElement& returnValue)
    {
        auto flyoutBase = Controls::Primitives::FlyoutBase::GetAttachedFlyout(button);
        if (!flyoutBase)
        {
            return false;
        }

        if (auto flyout = flyoutBase.try_as<Controls::Flyout>())
        {
            if (auto flyoutContent = flyout.Content())
            {
                returnValue = flyoutContent;
                return true;
            }
        }

        return false;
    }

    // The InkToolbar owns the InkButtonManager (unique_ptr) for its lifetime, so strengthening never fails.
    // get_weak() yields a weak_ref of the implementation type, so resolve to the impl and project it here.
    Controls::InkToolbar InkButtonManager::ReferenceInkToolbar() const
    {
        auto inkToolbar = m_inkToolbar.get();
        if (!inkToolbar)
        {
            throw winrt::hresult_error(E_UNEXPECTED);
        }
        return inkToolbar.as<Controls::InkToolbar>();
    }

    bool InkButtonManager::AddButton(Xaml::UIElement const& child)
    {
        if (auto toolButton = child.try_as<Controls::InkToolbarToolButton>())
        {
            switch (toolButton.ToolKind())
            {
            case Controls::InkToolbarTool::BallpointPen:
                if (m_ballpointPenButton.get()) { return false; }
                m_ballpointPenButton = winrt::make_weak(child);
                AddHandlers(child, &m_ballpointPenButtonEventTokens);
                return true;

            case Controls::InkToolbarTool::CustomPen:
            {
                for (auto const& weak : m_customPenButtons)
                {
                    if (weak.get() == child) { return false; }
                }
                m_customPenButtonsEventTokens.push_back(ManagedButtonEventTokens());
                m_customPenButtons.push_back(winrt::make_weak(child));
                AddHandlers(child, &m_customPenButtonsEventTokens.back());
                return true;
            }

            case Controls::InkToolbarTool::CustomTool:
            {
                for (auto const& weak : m_customToolButtons)
                {
                    if (weak.get() == child) { return false; }
                }
                m_customToolButtonsEventTokens.push_back(ManagedButtonEventTokens());
                m_customToolButtons.push_back(winrt::make_weak(child));
                AddHandlers(child, &m_customToolButtonsEventTokens.back());
                return true;
            }

            case Controls::InkToolbarTool::Eraser:
                if (m_eraserButton.get()) { return false; }
                m_eraserButton = winrt::make_weak(child);
                AddHandlers(child, &m_eraserButtonEventTokens);
                return true;

            case Controls::InkToolbarTool::Highlighter:
                if (m_highlighterButton.get()) { return false; }
                m_highlighterButton = winrt::make_weak(child);
                AddHandlers(child, &m_highlighterButtonEventTokens);
                return true;

            case Controls::InkToolbarTool::Pencil:
                if (m_pencilButton.get()) { return false; }
                m_pencilButton = winrt::make_weak(child);
                AddHandlers(child, &m_pencilButtonEventTokens);
                return true;

            default:
                throw winrt::hresult_error(E_UNEXPECTED, L"No code for this kind of tool button");
            }
        }

        if (auto toggleButton = child.try_as<Controls::InkToolbarToggleButton>())
        {
            switch (toggleButton.ToggleKind())
            {
            case Controls::InkToolbarToggle::Custom:
            {
                for (auto const& weak : m_customToggleButtons)
                {
                    if (weak.get() == child) { return false; }
                }
                m_customToggleButtonsEventTokens.push_back(ManagedButtonEventTokens());
                m_customToggleButtons.push_back(winrt::make_weak(child));
                AddHandlers(child, &m_customToggleButtonsEventTokens.back());
                return true;
            }

            case Controls::InkToolbarToggle::Ruler:
                if (m_rulerButton.get()) { return false; }
                m_rulerButton = winrt::make_weak(child);
                AddHandlers(child, &m_rulerButtonEventTokens);
                return true;

            default:
                throw winrt::hresult_error(E_UNEXPECTED, L"No code for this kind of toggle button");
            }
        }

        if (auto menuButton = child.try_as<Controls::InkToolbarMenuButton>())
        {
            switch (menuButton.MenuKind())
            {
            case Controls::InkToolbarMenuKind::Stencil:
                if (m_stencilButton.get()) { return false; }
                m_stencilButton = winrt::make_weak(child);
                AddHandlers(child, &m_stencilButtonEventTokens);
                return true;

            default:
                throw winrt::hresult_error(E_UNEXPECTED, L"No code for this kind of menu button");
            }
        }

        return false;
    }

    void InkButtonManager::RemoveButton(Xaml::UIElement const& child)
    {
        if (auto toolButton = child.try_as<Controls::InkToolbarToolButton>())
        {
            switch (toolButton.ToolKind())
            {
            case Controls::InkToolbarTool::BallpointPen:
                if (auto safeButton = m_ballpointPenButton.get(); safeButton == child)
                {
                    RemoveHandlers(&m_ballpointPenButtonEventTokens, safeButton);
                    m_ballpointPenButton = nullptr;
                }
                return;

            case Controls::InkToolbarTool::CustomPen:
                for (size_t index = 0; index < m_customPenButtons.size(); ++index)
                {
                    if (auto safeButton = m_customPenButtons[index].get(); safeButton && safeButton == child)
                    {
                        RemoveHandlers(&m_customPenButtonsEventTokens[index], safeButton);
                        m_customPenButtons.erase(m_customPenButtons.begin() + index);
                        m_customPenButtonsEventTokens.erase(m_customPenButtonsEventTokens.cbegin() + index);
                        return;
                    }
                }
                return;

            case Controls::InkToolbarTool::CustomTool:
                for (size_t index = 0; index < m_customToolButtons.size(); ++index)
                {
                    if (auto safeButton = m_customToolButtons[index].get(); safeButton && safeButton == child)
                    {
                        RemoveHandlers(&m_customToolButtonsEventTokens[index], safeButton);
                        m_customToolButtons.erase(m_customToolButtons.begin() + index);
                        m_customToolButtonsEventTokens.erase(m_customToolButtonsEventTokens.cbegin() + index);
                        return;
                    }
                }
                return;

            case Controls::InkToolbarTool::Eraser:
                if (auto safeButton = m_eraserButton.get(); safeButton == child)
                {
                    RemoveHandlers(&m_eraserButtonEventTokens, safeButton);
                    m_eraserButton = nullptr;
                }
                return;

            case Controls::InkToolbarTool::Highlighter:
                if (auto safeButton = m_highlighterButton.get(); safeButton == child)
                {
                    RemoveHandlers(&m_highlighterButtonEventTokens, safeButton);
                    m_highlighterButton = nullptr;
                }
                return;

            case Controls::InkToolbarTool::Pencil:
                if (auto safeButton = m_pencilButton.get(); safeButton == child)
                {
                    RemoveHandlers(&m_pencilButtonEventTokens, safeButton);
                    m_pencilButton = nullptr;
                }
                return;

            default:
                throw winrt::hresult_error(E_UNEXPECTED, L"No code for this kind of tool button");
            }
        }

        if (auto toggleButton = child.try_as<Controls::InkToolbarToggleButton>())
        {
            switch (toggleButton.ToggleKind())
            {
            case Controls::InkToolbarToggle::Custom:
                for (size_t index = 0; index < m_customToggleButtons.size(); ++index)
                {
                    if (auto safeButton = m_customToggleButtons[index].get(); safeButton && safeButton == child)
                    {
                        RemoveHandlers(&m_customToggleButtonsEventTokens[index], safeButton);
                        m_customToggleButtons.erase(m_customToggleButtons.begin() + index);
                        m_customToggleButtonsEventTokens.erase(m_customToggleButtonsEventTokens.cbegin() + index);
                        return;
                    }
                }
                return;

            case Controls::InkToolbarToggle::Ruler:
                if (auto safeButton = m_rulerButton.get(); safeButton == child)
                {
                    RemoveHandlers(&m_rulerButtonEventTokens, safeButton);
                    m_rulerButton = nullptr;
                }
                return;

            default:
                throw winrt::hresult_error(E_UNEXPECTED, L"No code for this kind of toggle button");
            }
        }

        if (auto menuButton = child.try_as<Controls::InkToolbarMenuButton>())
        {
            switch (menuButton.MenuKind())
            {
            case Controls::InkToolbarMenuKind::Stencil:
                if (auto safeButton = m_stencilButton.get(); safeButton == child)
                {
                    RemoveHandlers(&m_stencilButtonEventTokens, safeButton);
                    m_stencilButton = nullptr;
                }
                return;

            default:
                throw winrt::hresult_error(E_UNEXPECTED, L"No code for this kind of menu button");
            }
        }
    }

    std::vector<Xaml::UIElement> InkButtonManager::AutoPopulate(Controls::InkToolbarInitialControls autoPopulate)
    {
        std::vector<Xaml::UIElement> added;

        if (autoPopulate == Controls::InkToolbarInitialControls::All
            || autoPopulate == Controls::InkToolbarInitialControls::PensOnly)
        {
            AutoPopulateSystemPens(added);
        }

        if (autoPopulate == Controls::InkToolbarInitialControls::All
            || autoPopulate == Controls::InkToolbarInitialControls::AllExceptPens)
        {
            AutoPopulateEraser(added);
            // LIFT DELTA: RS2 quirk (QuirkUsePreRedstone2InkToobarBehaviors) is always false in the lift,
            // so we always take the modern stencil path (never the legacy ruler-only path).
            AutoPopulateStencil(added);
        }

        return added;
    }

    void InkButtonManager::AutoPopulateSystemPens(std::vector<Xaml::UIElement>& added)
    {
        if (!m_ballpointPenButton.get())
        {
            auto button = winrt::make<InkToolbarBallpointPenButton>().as<Xaml::UIElement>();
            AddButton(button);
            added.push_back(button);
        }

        if (!m_pencilButton.get())
        {
            auto button = winrt::make<InkToolbarPencilButton>().as<Xaml::UIElement>();
            AddButton(button);
            added.push_back(button);
        }

        if (!m_highlighterButton.get())
        {
            auto button = winrt::make<InkToolbarHighlighterButton>().as<Xaml::UIElement>();
            AddButton(button);
            added.push_back(button);
        }
    }

    void InkButtonManager::AutoPopulateEraser(std::vector<Xaml::UIElement>& added)
    {
        if (!m_eraserButton.get())
        {
            auto button = winrt::make<InkToolbarEraserButton>().as<Xaml::UIElement>();
            AddButton(button);
            added.push_back(button);
        }
    }

    void InkButtonManager::AutoPopulateRuler(std::vector<Xaml::UIElement>& added)
    {
        if (!m_rulerButton.get())
        {
            auto button = winrt::make<InkToolbarRulerButton>().as<Xaml::UIElement>();
            AddButton(button);
            added.push_back(button);
        }
    }

    void InkButtonManager::AutoPopulateStencil(std::vector<Xaml::UIElement>& added)
    {
        if (!m_stencilButton.get())
        {
            auto button = winrt::make<InkToolbarStencilButton>().as<Xaml::UIElement>();
            AddButton(button);
            added.push_back(button);
        }
    }

    // Hook up handlers for pointer manipulation and other important events. We watch Click (not Tapped)
    // because a button can become selected without a Tapped event.
    void InkButtonManager::AddHandlers(Xaml::UIElement const& button, ManagedButtonEventTokens* managed)
    {
        // Keep handledEventsToo without boxing delegates into IReference<T>.
        auto& target = Xaml::implementation::UIElement::node(button);
        managed->RightTappedRegistrationToken = target.AddEvent(L"Microsoft.UI.Xaml.UIElement.RightTapped", m_buttonRightTappedEventHandler, true);
        managed->DoubleTappedRegistrationToken = target.AddEvent(L"Microsoft.UI.Xaml.UIElement.DoubleTapped", m_buttonDoubleTappedEventHandler, true);
        managed->HoldingRegistrationToken = target.AddEvent(L"Microsoft.UI.Xaml.UIElement.Holding", m_buttonHoldingEventHandler, true);
        managed->KeyDownRegistrationToken = target.AddEvent(L"Microsoft.UI.Xaml.UIElement.KeyDown", m_buttonKeyDownEventHandler, true);

        auto buttonAsToggleButton = button.as<Controls::Primitives::ToggleButton>();
        auto buttonAsButtonBase = button.as<Controls::Primitives::ButtonBase>();

        managed->CheckedRegistrationToken = buttonAsToggleButton.Checked(m_buttonCheckedHandler);
        managed->UncheckedRegistrationToken = buttonAsToggleButton.Unchecked(m_buttonUncheckedHandler);
        managed->IndeterminateRegistrationToken = buttonAsToggleButton.Indeterminate(m_buttonIndeterminateHandler);
        managed->ClickRegistrationToken = buttonAsButtonBase.Click(m_buttonClickHandler);
    }

    void InkButtonManager::RemoveHandlers(ManagedButtonEventTokens* button, Xaml::UIElement const& safeButton)
    {
        if (safeButton)
        {
            auto& target = Xaml::implementation::UIElement::node(safeButton);
            target.RemoveEvent(L"Microsoft.UI.Xaml.UIElement.RightTapped", button->RightTappedRegistrationToken);
            target.RemoveEvent(L"Microsoft.UI.Xaml.UIElement.DoubleTapped", button->DoubleTappedRegistrationToken);
            target.RemoveEvent(L"Microsoft.UI.Xaml.UIElement.Holding", button->HoldingRegistrationToken);
            target.RemoveEvent(L"Microsoft.UI.Xaml.UIElement.KeyDown", button->KeyDownRegistrationToken);

            auto buttonAsToggleButton = safeButton.as<Controls::Primitives::ToggleButton>();
            buttonAsToggleButton.Checked(button->CheckedRegistrationToken);
            buttonAsToggleButton.Unchecked(button->UncheckedRegistrationToken);
            buttonAsToggleButton.Indeterminate(button->IndeterminateRegistrationToken);

            auto buttonAsButtonBase = safeButton.as<Controls::Primitives::ButtonBase>();
            buttonAsButtonBase.Click(button->ClickRegistrationToken);
        }
    }

    void InkButtonManager::ClearCustomButtons(
        std::vector<ManagedButtonEventTokens>& eventTokens,
        std::vector<winrt::weak_ref<Xaml::UIElement>>& trackerVector)
    {
        for (size_t i = 0; i < eventTokens.size() && i < trackerVector.size(); ++i)
        {
            if (auto safeButton = trackerVector[i].get())
            {
                RemoveHandlers(&eventTokens[i], safeButton);
            }
        }
        trackerVector.clear();
        eventTokens.clear();
    }

    unsigned InkButtonManager::PenCount() const
    {
        return (m_ballpointPenButton.get() ? 1 : 0)
            + (m_pencilButton.get() ? 1 : 0)
            + (m_highlighterButton.get() ? 1 : 0)
            + static_cast<unsigned>(m_customPenButtons.size());
    }

    unsigned InkButtonManager::ToolCount() const
    {
        return PenCount()
            + (m_eraserButton.get() ? 1 : 0)
            + static_cast<unsigned>(m_customToolButtons.size());
    }

    unsigned InkButtonManager::MenuCount() const
    {
        return (m_stencilButton.get() ? 1 : 0);
    }

    std::vector<Controls::InkToolbarPenButton> InkButtonManager::GetSystemPenButtons() const
    {
        std::vector<Controls::InkToolbarPenButton> buttons;

        if (auto b = m_ballpointPenButton.get()) { buttons.push_back(b.as<Controls::InkToolbarPenButton>()); }
        if (auto b = m_pencilButton.get()) { buttons.push_back(b.as<Controls::InkToolbarPenButton>()); }
        if (auto b = m_highlighterButton.get()) { buttons.push_back(b.as<Controls::InkToolbarPenButton>()); }

        return buttons;
    }

    std::vector<Controls::InkToolbarCustomPenButton> InkButtonManager::GetCustomPenButtons() const
    {
        std::vector<Controls::InkToolbarCustomPenButton> buttons;
        for (auto const& weak : m_customPenButtons)
        {
            if (auto b = weak.get()) { buttons.push_back(b.as<Controls::InkToolbarCustomPenButton>()); }
        }
        return buttons;
    }

    std::vector<Controls::InkToolbarPenButton> InkButtonManager::GetAllPenButtons() const
    {
        std::vector<Controls::InkToolbarPenButton> buttons = GetSystemPenButtons();
        for (auto const& custom : GetCustomPenButtons())
        {
            buttons.push_back(custom.as<Controls::InkToolbarPenButton>());
        }
        return buttons;
    }

    Controls::InkToolbarPenButton InkButtonManager::GetFirstPenButton() const
    {
        if (auto b = m_ballpointPenButton.get()) { return b.as<Controls::InkToolbarPenButton>(); }
        if (auto b = m_pencilButton.get()) { return b.as<Controls::InkToolbarPenButton>(); }
        if (auto b = m_highlighterButton.get()) { return b.as<Controls::InkToolbarPenButton>(); }
        if (!m_customPenButtons.empty())
        {
            if (auto b = m_customPenButtons.front().get()) { return b.as<Controls::InkToolbarPenButton>(); }
        }
        return nullptr;
    }

    Controls::InkToolbarPenButton InkButtonManager::GetLastPenButton() const
    {
        if (!m_customPenButtons.empty())
        {
            if (auto b = m_customPenButtons.back().get()) { return b.as<Controls::InkToolbarPenButton>(); }
        }
        if (auto b = m_highlighterButton.get()) { return b.as<Controls::InkToolbarPenButton>(); }
        if (auto b = m_pencilButton.get()) { return b.as<Controls::InkToolbarPenButton>(); }
        if (auto b = m_ballpointPenButton.get()) { return b.as<Controls::InkToolbarPenButton>(); }
        return nullptr;
    }

    // Returns the relative button, or nullptr if no such button is found.
    Controls::InkToolbarToolButton InkButtonManager::GetRelativeButton(
        RelativeButton relative,
        Controls::InkToolbarToolButton const& relativeTo) const
    {
        std::vector<Controls::InkToolbarToolButton> buttons;
        ForEachToolButton([&buttons](Controls::InkToolbarToolButton const& button)
        {
            // Only consider visible buttons.
            if (button.as<Xaml::UIElement>().Visibility() == Xaml::Visibility::Visible)
            {
                buttons.push_back(button);
            }
        });

        if (buttons.empty())
        {
            return nullptr;
        }

        switch (relative)
        {
        case RelativeButton::First:
            return buttons.front();
        case RelativeButton::Last:
            return buttons.back();
        default:
            break;
        }

        unsigned buttonIndex = 0;
        bool found = false;
        for (unsigned i = 0; i < buttons.size(); ++i)
        {
            if (buttons[i] == relativeTo)
            {
                buttonIndex = i;
                found = true;
                break;
            }
        }

        if (!found)
        {
            return nullptr;
        }

        switch (relative)
        {
        case RelativeButton::Previous:
            if (buttonIndex == 0) { return nullptr; }   // Reached the first button, do not wrap around.
            return buttons[buttonIndex - 1];

        case RelativeButton::Next:
            if (buttonIndex == (buttons.size() - 1)) { return nullptr; }   // Reached the last button, no wrap.
            return buttons[buttonIndex + 1];

        default:
            throw winrt::hresult_invalid_argument(L"InkButtonManager: Got unexpected RelativeButton");
        }
    }

    Controls::InkToolbarToolButton InkButtonManager::GetFirstToolButton() const
    {
        return GetRelativeButton(RelativeButton::First, nullptr);
    }

    Controls::InkToolbarToolButton InkButtonManager::GetLastToolButton() const
    {
        return GetRelativeButton(RelativeButton::Last, nullptr);
    }

    std::vector<Controls::InkToolbarCustomToolButton> InkButtonManager::GetCustomToolButtons() const
    {
        std::vector<Controls::InkToolbarCustomToolButton> buttons;
        for (auto const& weak : m_customToolButtons)
        {
            if (auto b = weak.get()) { buttons.push_back(b.as<Controls::InkToolbarCustomToolButton>()); }
        }
        return buttons;
    }

    std::vector<Controls::InkToolbarCustomToggleButton> InkButtonManager::GetCustomToggleButtons() const
    {
        std::vector<Controls::InkToolbarCustomToggleButton> buttons;
        for (auto const& weak : m_customToggleButtons)
        {
            if (auto b = weak.get()) { buttons.push_back(b.as<Controls::InkToolbarCustomToggleButton>()); }
        }
        return buttons;
    }

    Controls::InkToolbarEraserButton InkButtonManager::GetEraserButton() const
    {
        if (auto b = m_eraserButton.get()) { return b.as<Controls::InkToolbarEraserButton>(); }
        return nullptr;
    }

    Controls::InkToolbarRulerButton InkButtonManager::GetRulerButton() const
    {
        if (auto b = m_rulerButton.get()) { return b.as<Controls::InkToolbarRulerButton>(); }
        return nullptr;
    }

    Controls::InkToolbarStencilButton InkButtonManager::GetStencilButton() const
    {
        if (auto b = m_stencilButton.get()) { return b.as<Controls::InkToolbarStencilButton>(); }
        return nullptr;
    }

    Controls::InkToolbarToolButton InkButtonManager::GetToolButton(Controls::InkToolbarTool tool) const
    {
        switch (tool)
        {
        case Controls::InkToolbarTool::BallpointPen:
            if (auto b = m_ballpointPenButton.get()) { return b.as<Controls::InkToolbarToolButton>(); }
            break;
        case Controls::InkToolbarTool::Highlighter:
            if (auto b = m_highlighterButton.get()) { return b.as<Controls::InkToolbarToolButton>(); }
            break;
        case Controls::InkToolbarTool::Pencil:
            if (auto b = m_pencilButton.get()) { return b.as<Controls::InkToolbarToolButton>(); }
            break;
        case Controls::InkToolbarTool::Eraser:
            if (auto b = m_eraserButton.get()) { return b.as<Controls::InkToolbarToolButton>(); }
            break;
        default:
            break;
        }
        return nullptr;
    }

    Controls::InkToolbarToggleButton InkButtonManager::GetToggleButton(Controls::InkToolbarToggle toggle) const
    {
        switch (toggle)
        {
        case Controls::InkToolbarToggle::Ruler:
            if (auto b = m_rulerButton.get()) { return b.as<Controls::InkToolbarToggleButton>(); }
            break;
        default:
            break;
        }
        return nullptr;
    }

    Controls::InkToolbarMenuButton InkButtonManager::GetMenuButton(Controls::InkToolbarMenuKind menu) const
    {
        switch (menu)
        {
        case Controls::InkToolbarMenuKind::Stencil:
            if (auto b = m_stencilButton.get()) { return b.as<Controls::InkToolbarMenuButton>(); }
            break;
        default:
            break;
        }
        return nullptr;
    }

    bool InkButtonManager::IsOneOfOurs(Xaml::UIElement const& child) const
    {
        bool found = false;
        ForEachButton([&](Xaml::UIElement const& button)
        {
            if (button == child) { found = true; }
        });
        return found;
    }

    void InkButtonManager::OnButtonRightTapped(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::RightTappedRoutedEventArgs const& args)
    {
        // False == not 'normal' activation (not left-click).
        ButtonAction(sender, false);
        args.Handled(true);
    }

    void InkButtonManager::OnButtonDoubleTapped(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::DoubleTappedRoutedEventArgs const& args)
    {
        // Do not handle double tap because we also receive two click events. This messes up toggle buttons.
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
    }

    void InkButtonManager::OnButtonHolding(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::HoldingRoutedEventArgs const& args)
    {
        // False == not 'normal' activation (not left-click).
        ButtonAction(sender, false);
        args.Handled(true);
    }

    void InkButtonManager::OnButtonKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args)
    {
        auto child = sender.as<Xaml::UIElement>();
        auto key = args.Key();

        // Pass keystrokes other than Enter up to InkToolbar because ToggleButton doesn't respond to Enter.
        // Space triggers Toggle -> OnClick -> ButtonAction, so it's covered there; we intentionally ignore it here.
        if (key != winrt::Windows::System::VirtualKey::Enter)
        {
            winrt::get_self<InkToolbar>(ReferenceInkToolbar())->OnUnhandledButtonKeyPress(child, args);
            return;
        }

        // For InkToolbarToggleButtons, the Enter key is ignored by CheckBox, so we toggle manually here.
        bool shouldToggle = false;
        bool isChecked = false;
        Controls::Primitives::ToggleButton senderAsToggle{ nullptr };

        auto senderAsInkToolbarToggleButton = sender.try_as<Controls::InkToolbarToggleButton>();
        Controls::InkToolbarMenuButton senderAsInkToolbarMenuButton{ nullptr };

        if (senderAsInkToolbarToggleButton)
        {
            shouldToggle = true;
            isChecked = InkToolbar::IsButtonChecked(senderAsInkToolbarToggleButton);
            senderAsToggle = sender.as<Controls::Primitives::ToggleButton>();
        }
        else
        {
            // Toggle actions for InkToolbarMenuButtons are managed in ExecuteMenuAction. Don't do anything here.
            senderAsInkToolbarMenuButton = sender.try_as<Controls::InkToolbarMenuButton>();
            if (senderAsInkToolbarMenuButton)
            {
                shouldToggle = false;
            }
        }

        if (shouldToggle && senderAsToggle)
        {
            senderAsToggle.IsChecked(winrt::box_value(!isChecked).as<winrt::Windows::Foundation::IReference<bool>>());
        }

        // Pressing Enter on an InkToolbarMenuButton (a ToggleButton) triggers KeyDown AND Click; don't call
        // ButtonAction here for menu buttons as it will be called again on Click.
        if (!senderAsInkToolbarMenuButton)
        {
            // Enter/return always behave like left-click; pass true for "normal activation".
            ButtonAction(sender, true);
        }

        args.Handled(true);
    }

    void InkButtonManager::OnButtonChecked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);
        DispatchButtonCheckStateChanged(sender, true);
    }

    void InkButtonManager::OnButtonUnchecked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);
        DispatchButtonCheckStateChanged(sender, false);
    }

    void InkButtonManager::OnButtonIndeterminate(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);
        // We don't support this state; if a button is in it, an app manipulated it. Treat as unchecked.
        auto child = sender.as<Xaml::UIElement>();
        winrt::get_self<InkToolbar>(ReferenceInkToolbar())->OnCheckStateChanged(child, false);
    }

    void InkButtonManager::OnButtonClick(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);
        // True == 'normal' activation (left-click).
        ButtonAction(sender, true);
    }

    void InkButtonManager::ButtonAction(winrt::Windows::Foundation::IInspectable const& sender, bool isNormalActivation)
    {
        if (auto toolButton = sender.try_as<Controls::InkToolbarToolButton>())
        {
            winrt::get_self<InkToolbar>(ReferenceInkToolbar())->ExecuteToolAction(toolButton, isNormalActivation);
            return;
        }

        if (auto toggleButton = sender.try_as<Controls::InkToolbarToggleButton>())
        {
            winrt::get_self<InkToolbar>(ReferenceInkToolbar())->ExecuteToggleAction(toggleButton);
            return;
        }

        if (auto menuButton = sender.try_as<Controls::InkToolbarMenuButton>())
        {
            winrt::get_self<InkToolbar>(ReferenceInkToolbar())->ExecuteMenuAction(menuButton, isNormalActivation);
            return;
        }
    }

    // The checked event is delivered *before* the pointer event that caused it, which would make the pointer
    // event appear to land on an already-selected button (opening its L3). So we post to the dispatcher to
    // run *after* pending pointer events. The posted call reads the button's state when it runs, not the state at
    // post time: if the state changed again in between (e.g. IsStencilButtonChecked set to true then false), a stale
    // value would set the property back, change IsChecked again and post again, forever.
    void InkButtonManager::DispatchButtonCheckStateChanged(winrt::Windows::Foundation::IInspectable const& sender, bool check)
    {
        UNREFERENCED_PARAMETER(check);
        auto child = sender.as<Xaml::UIElement>();
        auto toolbar = ReferenceInkToolbar();

        if (auto dispatcherQueue = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread())
        {
            dispatcherQueue.TryEnqueue([toolbar, child]()
            {
                auto isChecked = child.as<Controls::Primitives::ToggleButton>().IsChecked();
                // Indeterminate is treated as unchecked, as in OnButtonIndeterminate.
                winrt::get_self<InkToolbar>(toolbar)->OnCheckStateChanged(child, isChecked && isChecked.Value());
            });
        }
    }

    void InkButtonManager::ForEachButton(std::function<void(Xaml::UIElement const&)> function) const
    {
        if (auto b = m_ballpointPenButton.get()) { function(b); }
        if (auto b = m_pencilButton.get()) { function(b); }
        if (auto b = m_highlighterButton.get()) { function(b); }
        if (auto b = m_eraserButton.get()) { function(b); }
        if (auto b = m_rulerButton.get()) { function(b); }
        if (auto b = m_stencilButton.get()) { function(b); }

        for (auto const& weak : m_customPenButtons) { if (auto b = weak.get()) { function(b); } }
        for (auto const& weak : m_customToolButtons) { if (auto b = weak.get()) { function(b); } }
        for (auto const& weak : m_customToggleButtons) { if (auto b = weak.get()) { function(b); } }
    }

    void InkButtonManager::ForEachToolButton(std::function<void(Controls::InkToolbarToolButton const&)> function) const
    {
        if (auto b = m_ballpointPenButton.get()) { function(b.as<Controls::InkToolbarToolButton>()); }
        if (auto b = m_pencilButton.get()) { function(b.as<Controls::InkToolbarToolButton>()); }
        if (auto b = m_highlighterButton.get()) { function(b.as<Controls::InkToolbarToolButton>()); }
        if (auto b = m_eraserButton.get()) { function(b.as<Controls::InkToolbarToolButton>()); }
        for (auto const& weak : m_customPenButtons) { if (auto b = weak.get()) { function(b.as<Controls::InkToolbarToolButton>()); } }
        for (auto const& weak : m_customToolButtons) { if (auto b = weak.get()) { function(b.as<Controls::InkToolbarToolButton>()); } }
    }

    void InkButtonManager::ForEachToggleButton(std::function<void(Controls::InkToolbarToggleButton const&)> function) const
    {
        if (auto b = m_rulerButton.get()) { function(b.as<Controls::InkToolbarToggleButton>()); }
        for (auto const& weak : m_customToggleButtons) { if (auto b = weak.get()) { function(b.as<Controls::InkToolbarToggleButton>()); } }
    }

    void InkButtonManager::ForEachMenuButton(std::function<void(Controls::InkToolbarMenuButton const&)> function) const
    {
        if (auto b = m_stencilButton.get()) { function(b.as<Controls::InkToolbarMenuButton>()); }
    }
}

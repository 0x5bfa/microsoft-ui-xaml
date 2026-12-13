// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/HubSection/HubSection.mux.h"
#include "controls/Hub/Hub.mux.h"
#include "runtime/HubSectionAutomationPeer/HubSectionAutomationPeer.mux.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    HubSection::HubSection()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::HubSection>())));
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(PaddingDescriptor, box_value(Xaml::Thickness{ 12, 10, 12, 0 }));
        initialize(HorizontalContentAlignmentDescriptor, box_value(Xaml::HorizontalAlignment::Left));
        initialize(VerticalContentAlignmentDescriptor, box_value(Xaml::VerticalAlignment::Top));
    }

    HubSection::Visual HubSection::default_content()
    {
        m_defaultContent = true;
        Controls::Border border;
        get_self<Xaml::implementation::FrameworkElement>(border.as<Element>())->scopeRoot = true;
        template_binding(border, Controls::Border::BackgroundProperty(), BackgroundProperty());
        template_binding(border, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(border, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        Controls::Grid grid;
        template_binding(grid, Element::MarginProperty(), PaddingProperty());
        template_binding(grid, Element::VerticalAlignmentProperty(), VerticalContentAlignmentProperty());
        border.Child(grid);
        for (auto unit : { GridUnitType::Auto, GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            grid.RowDefinitions().Append(row);
        }
        Shapes::Rectangle placeholder;
        placeholder.Name(L"HubHeaderPlaceholder");
        grid.Children().Append(placeholder);
        Controls::Grid header;
        Controls::Grid::SetRow(header, 1);
        grid.Children().Append(header);
        for (auto unit : { GridUnitType::Star, GridUnitType::Auto })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            header.ColumnDefinitions().Append(column);
        }
        for (bool more : { false, true })
        {
            Controls::Button button;
            button.Name(more ? L"SeeMoreButton" : L"HeaderButton");
            button.VerticalAlignment(Xaml::VerticalAlignment::Bottom);
            button.SetThemeResourceBinding(FontSizeProperty(), more ? L"HubSectionHeaderSeeMoreThemeFontSize" : L"HubSectionHeaderThemeFontSize");
            button.SetThemeResourceBinding(Element::MarginProperty(), more ? L"HubSectionHeaderSeeMoreThemeMargin" : L"HubSectionHeaderThemeMargin");
            button.SetThemeResourceBinding(ForegroundProperty(), L"HubSectionHeaderButtonForeground");
            if (more)
            {
                Controls::Grid::SetColumn(button, 1);
                button.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
            }
            else
            {
                template_binding(button, Controls::ContentControl::ContentTemplateProperty(), HeaderTemplateProperty());
                template_binding(button, Controls::ContentControl::ContentProperty(), HeaderProperty());
                template_binding(button, Element::HorizontalAlignmentProperty(), HorizontalContentAlignmentProperty());
            }
            header.Children().Append(button);
        }
        Controls::ContentPresenter content;
        content.Name(L"ContentPresenter");
        Controls::Grid::SetRow(content, 2);
        template_binding(content, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(content, Element::HorizontalAlignmentProperty(), HorizontalContentAlignmentProperty());
        template_binding(content, Element::VerticalAlignmentProperty(), VerticalContentAlignmentProperty());
        grid.Children().Append(content);
        return border;
    }

    void HubSection::Disconnect()
    {
        m_headerClick.revoke();
        m_moreClick.revoke();
        m_key.revoke();
        m_headerLoaded.revoke();
    }

    void HubSection::OnApplyTemplate()
    {
        Disconnect();
        auto weak = get_weak();
        if (auto header = GetTemplateChild(L"HeaderButton").try_as<Controls::Button>())
        {
            m_headerClick = header.Click(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto section = weak.get())
                    if (auto hub = section->ParentHub())
                    {
                        auto info = hub.as<Controls::ISemanticZoomInformation>();
                        auto zoom = info.SemanticZoomOwner();
                        if (zoom && info.IsZoomedInView() && zoom.ZoomedOutView() && zoom.CanChangeViews())
                            zoom.ToggleActiveView();
                    }
            });
            m_key = header.KeyDown(auto_revoke, [weak](auto const&, Input::KeyRoutedEventArgs const& args)
            {
                using Key = winrt::Windows::System::VirtualKey;
                auto original = args.OriginalKey();
                if (original >= Key::GamepadDPadUp && original <= Key::GamepadRightThumbstickLeft) return;
                if (auto section = weak.get())
                    if (auto hub = section->ParentHub())
                        if (get_self<Hub>(hub)->Navigate(section.as<Controls::HubSection>(), args.Key())) args.Handled(true);
            });
            m_headerLoaded = header.Loaded(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto section = weak.get()) section->RefreshHeader();
            });
        }
        if (auto more = GetTemplateChild(L"SeeMoreButton").try_as<Controls::Button>())
        {
            // TEXT_HUB_SEE_MORE keeps its existing framework MUI resource ID.
            wchar_t* text{};
            auto length = LoadStringW(reinterpret_cast<HMODULE>(&__ImageBase), 5102, reinterpret_cast<LPWSTR>(&text), 0);
            more.Content(box_value(length > 0 ? hstring(text, static_cast<uint32_t>(length)) : hstring(L"See more")));
            m_moreClick = more.Click(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto section = weak.get(); section && section->IsHeaderInteractive())
                    if (auto hub = section->ParentHub()) get_self<Hub>(hub)->HeaderClicked(section.as<Controls::HubSection>());
            });
        }
        RefreshHeader();
    }

    void HubSection::ParentHub(Controls::Hub const& value)
    {
        m_parent = value;
        if (!value) m_requestedFocus = Xaml::FocusState::Unfocused;
        RefreshHeader();
    }

    void HubSection::RefreshHeader()
    {
        if (!applied) return;
        auto hub = ParentHub();
        if (auto placeholder = GetTemplateChild(L"HubHeaderPlaceholder").try_as<Element>())
            placeholder.Height(hub ? get_self<Hub>(hub)->HeaderHeight() : 0);
        if (auto header = GetTemplateChild(L"HeaderButton").try_as<Controls::Button>())
        {
            bool zoom = hub && hub.as<Controls::ISemanticZoomInformation>().SemanticZoomOwner();
            header.Visibility(Header() || HeaderTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            header.IsHitTestVisible(zoom);
            header.IsTabStop(zoom);
            if (m_defaultContent)
                header.SetThemeResourceBinding(ForegroundProperty(), zoom ? L"HubSectionHeaderButtonForeground" : L"HubSectionHeaderForeground");
            Xaml::VisualStateManager::GoToState(header, zoom ? L"Normal" : L"ImitatedTextBlock", false);
        }
        if (auto more = GetTemplateChild(L"SeeMoreButton").try_as<Controls::Button>())
            more.Visibility(IsHeaderInteractive() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
    }

    void HubSection::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            Disconnect();
            m_defaultContent = false;
        }
        Control::replaced(key, old, next);
        if (&key == &HeaderDescriptor)
            if (auto hub = ParentHub()) get_self<Hub>(hub)->HeaderChanged(self().as<Controls::HubSection>());
        if (&key == &HeaderDescriptor || &key == &HeaderTemplateDescriptor || &key == &IsHeaderInteractiveDescriptor)
        {
            RefreshHeader();
            InvalidateArrange();
        }
    }

    bool HubSection::FocusHeader(Xaml::FocusState state)
    {
        auto button = GetTemplateChild(L"HeaderButton").try_as<Controls::Button>();
        return button && (Header() || HeaderTemplate()) && button.Focus(state);
    }

    bool HubSection::TakeFocus(Xaml::FocusState state, bool last)
    {
        if (!IsLoaded())
        {
            m_requestedFocus = state;
            m_last = last;
            return true;
        }
        if (last)
            if (auto target = Input::FocusManager::FindLastFocusableElement(self()).try_as<Visual>())
                if (target.Focus(state)) return true;
        if (FocusHeader(state)) return true;
        if (auto target = Input::FocusManager::FindFirstFocusableElement(self()).try_as<Visual>()) return target.Focus(state);
        return Focus(state);
    }

    void HubSection::loaded(bool live, bool deferred)
    {
        Control::loaded(live, deferred);
        if (live && m_requestedFocus != Xaml::FocusState::Unfocused)
            TakeFocus(std::exchange(m_requestedFocus, Xaml::FocusState::Unfocused), m_last);
    }

    HubSection::Peer HubSection::OnCreateAutomationPeer()
    {
        return Automation::Peers::HubSectionAutomationPeer(self().as<Controls::HubSection>());
    }
}

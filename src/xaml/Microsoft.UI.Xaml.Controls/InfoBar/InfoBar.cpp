// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_INFOBARTEMPLATE)
    InfoBar::Visual InfoBar::default_content()
    {
        using Panel = Controls::Primitives::InfoBarPanel;
        using Grid = Controls::Grid;
        using Text = Controls::TextBlock;
        using Presenter = Controls::ContentPresenter;
        using AP = Automation::AutomationProperties;

        Controls::Border frame;
        frame.Name(L"ContentRoot");
        frame.VerticalAlignment(Xaml::VerticalAlignment::Top);
        get_self<Xaml::implementation::FrameworkElement>(frame.as<Xaml::FrameworkElement>())->scopeRoot = true;
        template_binding(frame, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(frame, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(frame, Controls::Border::CornerRadiusProperty(), CornerRadiusProperty());

        auto group = [&](hstring const& name, std::initializer_list<wchar_t const*> names)
        {
            Xaml::VisualStateGroup states;
            get_self<Xaml::implementation::VisualStateGroup>(states)->name = name;
            for (auto item : names)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = item;
                states.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(frame).Append(states);
        };
        group(L"SeverityLevels", { L"Informational", L"Error", L"Warning", L"Success" });
        group(L"IconStates", { L"StandardIconVisible", L"UserIconVisible", L"NoIconVisible" });
        group(L"", { L"CloseButtonVisible", L"CloseButtonCollapsed" });
        group(L"InfoBarVisibility", { L"InfoBarVisible", L"InfoBarCollapsed" });
        group(L"", { L"ForegroundNotSet", L"ForegroundSet" });
        group(L"", { L"BannerContent", L"NoBannerContent" });

        Grid grid;
        grid.MinHeight(48);
        grid.Padding({ 16, 0, 0, 0 });
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star, GridUnitType::Auto })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            grid.ColumnDefinitions().Append(column);
        }
        for (int i = 0; i < 2; ++i)
        {
            Controls::RowDefinition row;
            row.Height({ 1, GridUnitType::Auto });
            grid.RowDefinitions().Append(row);
        }
        frame.Child(grid);

        Grid standard;
        standard.Name(L"StandardIconArea");
        for (auto name : { L"IconBackground", L"StandardIcon" })
        {
            Text part;
            part.Name(name);
            part.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
            part.FontSize(16);
            part.VerticalAlignment(Xaml::VerticalAlignment::Top);
            part.Margin({ 0, 16, 14, 16 });
            if (standard.Children().Size() == 0)
            {
                part.Text(L"\xF136");
                AP::SetAccessibilityView(part, Automation::Peers::AccessibilityView::Raw);
            }
            standard.Children().Append(part);
        }
        grid.Children().Append(standard);
        Controls::Border custom;
        custom.Name(L"UserIconBox");
        custom.VerticalAlignment(Xaml::VerticalAlignment::Top);
        custom.MaxWidth(16);
        custom.MaxHeight(16);
        custom.Margin({ 0, 16, 14, 16 });
        grid.Children().Append(custom);

        Panel banner;
        Grid::SetColumn(banner, 1);
        banner.Margin({ 0, 0, 16, 0 });
        banner.VerticalOrientationPadding({ 0, 14, 0, 18 });
        auto text = [&](hstring const& name, Identifier const& property, double left, double top)
        {
            Text block;
            block.Name(name);
            block.TextWrapping(Xaml::TextWrapping::WrapWholeWords);
            block.FontSize(14);
            template_binding(block, Text::TextProperty(), property);
            Panel::SetHorizontalOrientationMargin(block, { left, 14, 0, 0 });
            Panel::SetVerticalOrientationMargin(block, { 0, top, 0, 0 });
            banner.Children().Append(block);
        };
        text(L"Title", TitleProperty(), 0, 14);
        text(L"Message", MessageProperty(), 12, 4);
        Presenter action;
        action.VerticalAlignment(Xaml::VerticalAlignment::Top);
        Panel::SetHorizontalOrientationMargin(action, { 16, 8, 0, 0 });
        Panel::SetVerticalOrientationMargin(action, { 0, 12, 0, 0 });
        template_binding(action, Presenter::ContentProperty(), ActionButtonProperty());
        banner.Children().Append(action);
        grid.Children().Append(banner);

        Presenter content;
        content.Name(L"ContentArea");
        Grid::SetColumn(content, 1);
        content.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(content, Presenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(content, Presenter::ContentProperty(), ContentProperty());
        grid.Children().Append(content);

        Controls::Button close;
        close.Name(L"CloseButton");
        Grid::SetColumn(close, 2);
        template_binding(close, StyleProperty(), CloseButtonStyleProperty());
        template_binding(close, Primitives::ButtonBase::CommandProperty(), CloseButtonCommandProperty());
        template_binding(close, Primitives::ButtonBase::CommandParameterProperty(), CloseButtonCommandParameterProperty());
        if (!CloseButtonStyle())
        {
            close.Width(38);
            close.Height(38);
            close.Margin({ 5, 5, 5, 5 });
            close.VerticalAlignment(Xaml::VerticalAlignment::Top);
        }
        close.Content(Controls::SymbolIcon(Controls::Symbol::Cancel));
        grid.Children().Append(close);
        if (ReadLocalValue(AP::LandmarkTypeProperty()) == Xaml::DependencyProperty::UnsetValue())
            AP::SetLandmarkType(self(), Automation::Peers::AutomationLandmarkType::Custom);
        if (ReadLocalValue(AP::IsDialogProperty()) == Xaml::DependencyProperty::UnsetValue())
            AP::SetIsDialog(self(), true);
        m_defaultContent = true;
        return frame;
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/InfoBar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/InfoBarClosedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/InfoBarClosingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/InfoBarAutomationPeer/InfoBarAutomationPeer.h"
#include "Controls.InfoBarOpenedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using AP = Automation::AutomationProperties;
        using View = Automation::Peers::AccessibilityView;
        template<class Args>
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::InfoBar, Args>;

        struct SeverityInfo
        {
            wchar_t const* state;
            wchar_t const* icon;
            wchar_t const* glyph;

            hstring accessible_name() const
            {
                return bar_resource(L"InfoBarIconSeverity" + hstring(state) + L"Name", icon);
            }
        };

        SeverityInfo severity_info(InfoBarSeverity severity)
        {
            switch (severity)
            {
            case InfoBarSeverity::Success: return { L"Success", L"Success icon", L"\xF13E" };
            case InfoBarSeverity::Warning: return { L"Warning", L"Warning icon", L"\xF13C" };
            case InfoBarSeverity::Error: return { L"Error", L"Error icon", L"\xF13D" };
            default: return { L"Informational", L"Informational icon", L"\xF13F" };
            }
        }

        hstring opened_notification(hstring const& severity, hstring const& title, hstring const& message)
        {
            auto format = bar_resource(L"InfoBarOpenedNotification", L"%1!s! %2!s! %3!s!");
            DWORD_PTR arguments[]{ reinterpret_cast<DWORD_PTR>(severity.c_str()),
                reinterpret_cast<DWORD_PTR>(title.c_str()), reinterpret_cast<DWORD_PTR>(message.c_str()) };
            wchar_t* buffer{};
            auto length = FormatMessageW(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY |
                FORMAT_MESSAGE_ALLOCATE_BUFFER, format.c_str(), 0, 0, reinterpret_cast<wchar_t*>(&buffer), 0,
                reinterpret_cast<va_list*>(arguments));
            std::unique_ptr<wchar_t, decltype(&LocalFree)> storage(buffer, LocalFree);
            return length ? hstring(buffer, length) : severity + L" " + title + L" " + message;
        }
    }

    InfoBar::InfoBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InfoBar>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, Controls::InfoBarTemplateSettings{});
        initialize(IsTabStopDescriptor, box_value(false));
    }

    InfoBar::Peer InfoBar::OnCreateAutomationPeer()
    {
        return Automation::Peers::InfoBarAutomationPeer(self().as<Controls::InfoBar>());
    }

    void InfoBar::OnApplyTemplate()
    {
        m_templateApplied = true;
        m_closeButtonClickRevoker.revoke();
        if (auto close = GetTemplateChild(L"CloseButton").try_as<Controls::Button>())
        {
            m_closeButtonClickRevoker = close.Click(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->OnCloseButtonClick();
            });
            if (AP::GetName(close).empty()) AP::SetName(close, bar_resource(L"InfoBarCloseButtonName", L"Close"));
            Controls::ToolTip tooltip;
            tooltip.Content(box_value(bar_resource(L"InfoBarCloseButtonTooltip", L"Close")));
            Controls::ToolTipService::SetToolTip(close, tooltip);
        }
        AP::SetLocalizedLandmarkType(self(), bar_resource(L"InfoBarCustomLandmarkName", L"InfoBar"));
        UpdateVisibility(std::exchange(m_notifyOpen, false), true);
        UpdateSeverity();
        UpdateIcon();
        UpdateIconVisibility();
        UpdateCloseButton();
        UpdateForeground();
        UpdateContentPosition();
    }

    void InfoBar::OnCloseButtonClick()
    {
        raise<Handler<Object>>(L"Microsoft.UI.Xaml.Controls.InfoBar.CloseButtonClick", self().as<Controls::InfoBar>(), nullptr);
        m_lastCloseReason = InfoBarCloseReason::CloseButton;
        IsOpen(false);
    }

    void InfoBar::OnIsOpenChanged()
    {
        auto sender = self().as<Controls::InfoBar>();
        if (IsOpen())
        {
            m_lastCloseReason = InfoBarCloseReason::Programmatic;
            UpdateVisibility();
            raise<Handler<Controls::InfoBarOpenedEventArgs>>(L"Microsoft.UI.Xaml.Controls.InfoBar.Opened",
                sender, make<InfoBarOpenedEventArgs>());
            return;
        }

        auto args = make<InfoBarClosingEventArgs>(m_lastCloseReason);
        raise<Handler<Controls::InfoBarClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.InfoBar.Closing", sender, args);
        if (args.Cancel())
        {
            IsOpen(true);
            return;
        }
        UpdateVisibility();
        raise<Handler<Controls::InfoBarClosedEventArgs>>(L"Microsoft.UI.Xaml.Controls.InfoBar.Closed",
            sender, make<InfoBarClosedEventArgs>(m_lastCloseReason));
    }

    void InfoBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            m_closeButtonClickRevoker.revoke();
            m_templateApplied = m_defaultContent = false;
        }
        Control::replaced(key, old, next);
        if (&key == &IsOpenDescriptor) OnIsOpenChanged();
        else if (&key == &SeverityDescriptor) UpdateSeverity();
        else if (&key == &IconSourceDescriptor)
        {
            UpdateIcon();
            UpdateIconVisibility();
        }
        else if (&key == &IsIconVisibleDescriptor) UpdateIconVisibility();
        else if (&key == &IsClosableDescriptor) UpdateCloseButton();
        else if (&key == &ForegroundDescriptor) UpdateForeground();
        else if (&key == &TitleDescriptor || &key == &MessageDescriptor || &key == &ActionButtonDescriptor)
            UpdateContentPosition();
    }

    void InfoBar::UpdateVisibility(bool notify, bool force)
    {
        if (!m_templateApplied)
        {
            // Defer the notification until the template and automation peer are available.
            m_notifyOpen = true;
            return;
        }
        bool open = IsOpen();
        if (!force && open == m_isVisible) return;
        if (notify)
        {
            if (auto current = peer.get().try_as<Automation::Peers::InfoBarAutomationPeer>())
            {
                auto text = open ? opened_notification(severity_info(Severity()).accessible_name(), Title(), Message()) :
                    bar_resource(L"InfoBarClosedNotification", L"InfoBar dismissed");
                get_self<Automation::Peers::implementation::InfoBarAutomationPeer>(current)->Notify(open, Severity(), text);
            }
        }
        go_to_state(open ? L"InfoBarVisible" : L"InfoBarCollapsed", false);
        if (m_defaultContent) visual.get().Visibility(open ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        AP::SetAccessibilityView(self(), open ? View::Control : View::Raw);
        m_isVisible = open;
    }

    void InfoBar::UpdateSeverity()
    {
        if (!m_templateApplied) return;
        auto info = severity_info(Severity());
        if (auto icon = GetTemplateChild(L"StandardIcon").try_as<Element>())
        {
            AP::SetName(icon, info.accessible_name());
            if (m_defaultContent)
            {
                auto prefix = L"InfoBar" + hstring(info.state) + L"Severity";
                auto standard = icon.as<Controls::TextBlock>();
                standard.Text(info.glyph);
                standard.SetThemeResourceBinding(Controls::TextBlock::ForegroundProperty(), prefix + L"IconForeground");
                GetTemplateChild(L"IconBackground").as<Element>().SetThemeResourceBinding(
                    Controls::TextBlock::ForegroundProperty(), prefix + L"IconBackground");
                visual.get().as<Element>().SetThemeResourceBinding(Controls::Border::BackgroundProperty(), prefix + L"BackgroundBrush");
            }
        }
        go_to_state(info.state, false);
    }

    void InfoBar::UpdateIcon()
    {
        auto source = IconSource();
        auto icon = source ? source.CreateIconElement() : nullptr;
        TemplateSettings().IconElement(icon);
        if (m_defaultContent && m_templateApplied)
            GetTemplateChild(L"UserIconBox").as<Controls::Border>().Child(icon);
    }

    void InfoBar::UpdateIconVisibility()
    {
        if (!m_templateApplied) return;
        bool visible = IsIconVisible(), custom = !!IconSource();
        go_to_state(visible ? (custom ? L"UserIconVisible" : L"StandardIconVisible") : L"NoIconVisible", false);
        if (m_defaultContent)
        {
            GetTemplateChild(L"StandardIconArea").as<Element>().Visibility(
                visible && !custom ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            GetTemplateChild(L"UserIconBox").as<Element>().Visibility(
                visible && custom ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
    }

    void InfoBar::UpdateCloseButton()
    {
        if (!m_templateApplied) return;
        go_to_state(IsClosable() ? L"CloseButtonVisible" : L"CloseButtonCollapsed", false);
        if (m_defaultContent) GetTemplateChild(L"CloseButton").as<Element>().Visibility(
            IsClosable() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
    }

    void InfoBar::UpdateForeground()
    {
        if (!m_templateApplied) return;
        bool local = ReadLocalValue(ForegroundProperty()) != Xaml::DependencyProperty::UnsetValue();
        go_to_state(local ? L"ForegroundSet" : L"ForegroundNotSet", false);
        if (m_defaultContent)
        {
            for (auto name : { L"Title", L"Message" })
            {
                auto block = GetTemplateChild(name).as<Controls::TextBlock>();
                if (local) block.Foreground(Foreground());
                else block.SetThemeResourceBinding(Controls::TextBlock::ForegroundProperty(), L"InfoBar" + hstring(name) + L"Foreground");
            }
        }
    }

    void InfoBar::UpdateContentPosition()
    {
        if (!m_templateApplied) return;
        bool empty = Title().empty() && Message().empty() && !ActionButton();
        go_to_state(empty ? L"NoBannerContent" : L"BannerContent", false);
        if (m_defaultContent) Controls::Grid::SetRow(GetTemplateChild(L"ContentArea").as<Element>(), empty ? 0 : 1);
    }

    bool InfoBar::DefaultIsClosable() { return true; }

    bool InfoBar::DefaultIsIconVisible() { return true; }
}
#endif

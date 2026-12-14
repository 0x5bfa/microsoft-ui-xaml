// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PagerControl/PagerControl.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PagerControl/PagerControlSelectedIndexChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/PagerControlAutomationPeer/PagerControlAutomationPeer.mux.h"
#include "Controls.PagerControlTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using AP = Automation::AutomationProperties;
        constexpr wchar_t const* names[]{ L"FirstPageButton", L"PreviousPageButton", L"NextPageButton", L"LastPageButton" };
        constexpr wchar_t const* labels[]{ L"First page", L"Previous page", L"Next page", L"Last page" };
        constexpr wchar_t const* glyphs[]{ L"\xE892", L"\xE76B", L"\xE76C", L"\xE893" };
        constexpr int autoThreshold = 10;
        constexpr int infinitePageCount = 100;
    }

    PagerControl::PagerControl()
    {
        auto settings = make_self<PagerControlTemplateSettings>();
        settings->initialize(PagerControlTemplateSettings::PagesDescriptor, single_threaded_observable_vector<Object>());
        settings->initialize(PagerControlTemplateSettings::NumberPanelItemsDescriptor, make<ItemCollection>());
        initialize(TemplateSettingsDescriptor, settings.as<Controls::PagerControlTemplateSettings>());
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::PagerControl>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    PagerControl::Visual PagerControl::default_content()
    {
        m_defaultContent = true;
        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        grid.Name(L"RootGrid");
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        template_binding(grid, Controls::Grid::BorderBrushProperty(), BorderBrushProperty());
        template_binding(grid, Controls::Grid::BorderThicknessProperty(), BorderThicknessProperty());
        for (auto unit : { GridUnitType::Star, GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            grid.ColumnDefinitions().Append(column);
        }
        auto panel = [&](int column)
        {
            Controls::StackPanel stack;
            stack.Orientation(Controls::Orientation::Horizontal);
            Controls::Grid::SetColumn(stack, column);
            grid.Children().Append(stack);
            return stack;
        };
        auto navigation = [&](int index)
        {
            auto stack = panel(index);
            stack.HorizontalAlignment(index ? Xaml::HorizontalAlignment::Left : Xaml::HorizontalAlignment::Right);
            Identifier styles[]{ FirstButtonStyleProperty(), PreviousButtonStyleProperty(), NextButtonStyleProperty(), LastButtonStyleProperty() };
            for (int i = index; i < index + 2; ++i)
            {
                Controls::Button button;
                button.Name(names[i]);
                button.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
                button.Content(box_value(hstring(glyphs[i])));
                template_binding(button, Element::StyleProperty(), styles[i]);
                stack.Children().Append(button);
            }
        };
        navigation(0);
        auto boxes = panel(1);
        boxes.Name(L"BoxPanels");
        auto label = [&](hstring const& name)
        {
            Controls::TextBlock text;
            text.Name(name);
            text.VerticalAlignment(Xaml::VerticalAlignment::Center);
            text.Margin({ 5, 0, 5, 0 });
            boxes.Children().Append(text);
            return text;
        };
        template_binding(label(L"PrefixTextLabel"), Controls::TextBlock::TextProperty(), PrefixTextProperty());
        Controls::NumberBox number;
        number.Name(L"NumberBoxDisplay");
        number.Minimum(1);
        number.SmallChange(1);
        number.LargeChange(5);
        boxes.Children().Append(number);
        Controls::ComboBox combo;
        combo.Name(L"ComboBoxDisplay");
        combo.ItemsSource(TemplateSettings().Pages());
        boxes.Children().Append(combo);
        template_binding(label(L"SuffixTextLabel"), Controls::TextBlock::TextProperty(), SuffixTextProperty());
        label(L"TotalNumberOfPagesLabel");

        Controls::ItemsRepeater repeater;
        repeater.Name(L"NumberPanelItemsRepeater");
        repeater.ItemsSource(TemplateSettings().NumberPanelItems());
        Controls::StackLayout layout;
        layout.Orientation(Controls::Orientation::Horizontal);
        layout.Spacing(5);
        repeater.Layout(layout);
        Controls::Grid::SetColumn(repeater, 1);
        grid.Children().Append(repeater);
        Shapes::Rectangle indicator;
        indicator.Name(L"NumberPanelCurrentPageIndicator");
        indicator.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
        indicator.VerticalAlignment(Xaml::VerticalAlignment::Bottom);
        indicator.Height(2);
        indicator.RadiusX(1);
        indicator.RadiusY(1);
        indicator.SetThemeResourceBinding(Shapes::Shape::FillProperty(), L"PagerControlSelectionIndicatorForeground");
        Xaml::Media::Animation::TransitionCollection transitions;
        transitions.Append(Xaml::Media::Animation::RepositionThemeTransition{});
        indicator.Transitions(transitions);
        Controls::Grid::SetColumn(indicator, 1);
        grid.Children().Append(indicator);
        navigation(2);
        return grid;
    }

    void PagerControl::Disconnect()
    {
        m_ready = false;
        m_key.revoke();
        m_layout.revoke();
        m_selection.revoke();
        m_value.revoke();
        for (auto& click : m_clicks) click.revoke();
        m_combo = nullptr;
        m_number = nullptr;
        m_repeater = nullptr;
        m_indicator = nullptr;
    }

    void PagerControl::OnApplyTemplate()
    {
        Disconnect();
        if (PrefixText().empty()) PrefixText(bar_resource(L"PagerControlPrefixText", L"Page"));
        if (SuffixText().empty()) SuffixText(bar_resource(L"PagerControlSuffixText", L"of"));
        if (ReadLocalValue(AP::LandmarkTypeProperty()) == Xaml::DependencyProperty::UnsetValue())
            AP::SetLandmarkType(self(), Automation::Peers::AutomationLandmarkType::Navigation);
        auto weak = get_weak();
        if (auto grid = GetTemplateChild(L"RootGrid").try_as<Element>())
        {
            m_key = grid.KeyDown(auto_revoke, [weak](auto const&, Input::KeyRoutedEventArgs const& args)
            {
                using Key = winrt::Windows::System::VirtualKey;
                auto key = args.Key();
                bool left = key == Key::Left || key == Key::GamepadDPadLeft;
                if (!left && key != Key::Right && key != Key::GamepadDPadRight) return;
                if (auto pager = weak.get())
                    if (auto xamlRoot = pager->XamlRoot())
                    {
                        Input::FindNextElementOptions options;
                        options.SearchRoot(xamlRoot.Content());
                        Input::FocusManager::TryMoveFocus(left ? Input::FocusNavigationDirection::Left :
                            Input::FocusNavigationDirection::Right, options);
                    }
            });
        }
        for (int i = 0; i < 4; ++i)
            if (auto button = GetTemplateChild(names[i]).try_as<Controls::Button>())
            {
                auto text = bar_resource(L"PagerControl" + hstring(names[i]) + L"Text", labels[i]);
                AP::SetName(button, text);
                if (m_defaultContent) Controls::ToolTipService::SetToolTip(button, box_value(text));
                m_clicks[i] = button.Click(auto_revoke, [weak, i](auto const&, auto const&)
                {
                    if (auto pager = weak.get()) pager->Navigate(i);
                });
            }
        auto label = bar_resource(L"PagerControlPageText", L"Page");
        if (auto combo = GetTemplateChild(L"ComboBoxDisplay").try_as<Controls::ComboBox>())
        {
            m_combo = combo;
            AP::SetName(combo, label);
            m_selection = combo.SelectionChanged(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto pager = weak.get(); pager && !pager->m_updating)
                    if (auto combo = pager->m_combo.get(); combo && combo.SelectedIndex() >= 0)
                        pager->SelectedPageIndex(combo.SelectedIndex());
            });
        }
        if (auto number = GetTemplateChild(L"NumberBoxDisplay").try_as<Controls::NumberBox>())
        {
            m_number = number;
            AP::SetName(number, label);
            m_value = number.ValueChanged(auto_revoke, [weak](auto const&, auto const& args)
            {
                double value = args.NewValue();
                if (auto pager = weak.get(); pager && !pager->m_updating && value >= 1 && value <= INT32_MAX)
                    pager->SelectedPageIndex(static_cast<int32_t>(value) - 1);
            });
        }
        if (auto repeater = GetTemplateChild(L"NumberPanelItemsRepeater").try_as<Controls::ItemsRepeater>())
        {
            m_repeater = repeater;
            m_layout = repeater.LayoutUpdated(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto pager = weak.get()) pager->MoveIndicator();
            });
        }
        if (auto indicator = GetTemplateChild(L"NumberPanelCurrentPageIndicator").try_as<Element>()) m_indicator = indicator;
        m_ready = true;
        SelectionChanged(-1);
    }

    PagerControl::Mode PagerControl::EffectiveMode()
    {
        if (DisplayMode() != Mode::Auto) return DisplayMode();
        return NumberOfPages() >= 0 && NumberOfPages() < autoThreshold ? Mode::ComboBox : Mode::NumberBox;
    }

    void PagerControl::UpdateButtons()
    {
        using VisibilityMode = PagerControlButtonVisibility;
        VisibilityMode modes[]{ FirstButtonVisibility(), PreviousButtonVisibility(), NextButtonVisibility(), LastButtonVisibility() };
        int count = NumberOfPages();
        for (int i = 0; i < 4; ++i)
        {
            bool edge = i < 2 ? SelectedPageIndex() == 0 : count > 0 && SelectedPageIndex() == count - 1;
            bool collapsed = modes[i] == VisibilityMode::Hidden || (i == 3 && count < 0);
            bool hidden = edge && modes[i] == VisibilityMode::HiddenOnEdge;
            bool enabled = !edge && count != 0 && !collapsed;
            auto name = hstring(names[i]);
            go_to_state(name + (enabled ? L"Enabled" : L"Disabled"), false);
            go_to_state(name + (collapsed ? L"Collapsed" : hidden ? L"Hidden" : L"Visible"), false);
            if (m_defaultContent)
            {
                auto button = GetTemplateChild(name).as<Controls::Button>();
                button.Visibility(collapsed ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
                button.Opacity(hidden ? 0 : 1);
                button.IsEnabled(enabled);
            }
        }
    }

    void PagerControl::Refresh()
    {
        struct Guard
        {
            bool& updating;
            bool saved;
            ~Guard() { updating = saved; }
        } guard{ m_updating, std::exchange(m_updating, true) };

        auto mode = EffectiveMode();
        int count = NumberOfPages();
        go_to_state(mode == Mode::ButtonPanel ? L"NumberPanelVisible" :
            mode == Mode::ComboBox ? L"ComboBoxVisible" : L"NumberBoxVisible", false);
        go_to_state(count < 0 ? L"InfiniteItems" : L"FiniteItems", false);
        if (m_defaultContent)
        {
            auto visible = [&](hstring const& name, bool show)
            {
                GetTemplateChild(name).as<Element>().Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            };
            visible(L"BoxPanels", mode != Mode::ButtonPanel);
            visible(L"NumberBoxDisplay", mode == Mode::NumberBox);
            visible(L"ComboBoxDisplay", mode == Mode::ComboBox);
            visible(L"NumberPanelItemsRepeater", mode == Mode::ButtonPanel);
            visible(L"NumberPanelCurrentPageIndicator", mode == Mode::ButtonPanel && count != 0);
            visible(L"SuffixTextLabel", count >= 0);
            visible(L"TotalNumberOfPagesLabel", count >= 0);
            GetTemplateChild(L"TotalNumberOfPagesLabel").as<Controls::TextBlock>().Text(to_hstring(count));
        }
        if (DisplayMode() == Mode::Auto || mode == Mode::ComboBox)
        {
            auto pages = TemplateSettings().Pages();
            int size = static_cast<int>(pages.Size());
            int target = count < 0 ? std::max(size, infinitePageCount) : count;
            for (int i = size; i < target; ++i) pages.Append(box_value(i + 1));
            for (int i = size; i > target; --i) pages.RemoveAtEnd();
            if (auto combo = m_combo.get(); combo && SelectedPageIndex() < target)
                combo.SelectedIndex(SelectedPageIndex());
        }
        if (auto number = m_number.get())
        {
            number.Maximum(count < 0 ? INFINITY : static_cast<double>(count));
            if (count != 0 && m_defaultContent) number.Minimum(1);
            number.Value(static_cast<double>(SelectedPageIndex()) + 1);
        }
        if (mode == Mode::ButtonPanel) UpdateNumberPanel();
        UpdateButtons();
    }

    void PagerControl::UpdateNumberPanel()
    {
        // Zero represents an ellipsis. Keep the repeater index separate from the page index.
        std::vector<int32_t> pages;
        int count = NumberOfPages(), index = SelectedPageIndex();
        bool ends = ButtonPanelAlwaysShowFirstLastPageIndex();
        if (count < 0)
        {
            if (index < 3) pages = { 1, 2, 3, 4, 5 };
            else
            {
                pages = { 1, 0, index };
                if (index < INT32_MAX) pages.push_back(index + 1);
                if (index < INT32_MAX - 1) pages.push_back(index + 2);
            }
        }
        else if (count < 8)
        {
            for (int i = 1; i <= count; ++i) pages.push_back(i);
        }
        else if (index < 4)
        {
            pages = { 1, 2, 3, 4, 5 };
            if (ends) pages.insert(pages.end(), { 0, count });
        }
        else if (index >= count - 4)
        {
            if (ends) pages = { 1, 0 };
            for (int i = 4; i >= 0; --i) pages.push_back(count - i);
        }
        else
        {
            if (ends) pages = { 1, 0 };
            pages.insert(pages.end(), { index, index + 1, index + 2 });
            if (ends) pages.insert(pages.end(), { 0, count });
        }

        m_selectedButton = -1;
        for (size_t i = 0; i < pages.size(); ++i)
            if (pages[i] - 1 == index) m_selectedButton = static_cast<int32_t>(i);

        if (m_pages != pages || m_count != count)
        {
            auto items = TemplateSettings().NumberPanelItems();
            items.Clear();
            auto style = resource(L"PagerControlNumberPanelButtonStyle");
            auto label = bar_resource(L"PagerControlPageText", L"Page");
            for (int page : pages)
            {
                if (!page)
                {
                    Controls::SymbolIcon ellipsis;
                    ellipsis.Symbol(Symbol::More);
                    items.Append(ellipsis);
                    continue;
                }
                Controls::Button button;
                button.Content(box_value(page));
                if (style) button.Style(style->try_as<Xaml::Style>());
                button.Click([weak = get_weak(), page](auto const&, auto const&)
                {
                    if (auto pager = weak.get()) pager->SelectedPageIndex(page - 1);
                });
                AP::SetName(button, label + L" " + to_hstring(page));
                AP::SetPositionInSet(button, page);
                AP::SetSizeOfSet(button, std::max(0, count));
                items.Append(button);
            }
            m_pages = std::move(pages);
            m_count = count;
        }
        MoveIndicator();
    }

    void PagerControl::MoveIndicator()
    {
        if (EffectiveMode() != Mode::ButtonPanel || m_selectedButton < 0) return;
        auto indicator = m_indicator.get();
        auto repeater = m_repeater.get();
        if (!indicator || !repeater) return;
        if (auto button = repeater.TryGetElement(m_selectedButton).try_as<Element>())
        {
            auto origin = button.TransformToVisual(repeater).TransformPoint({ 0, 0 });
            if (indicator.Margin().Left != origin.X) indicator.Margin({ origin.X, 0, 0, 0 });
            if (indicator.Width() != button.ActualWidth()) indicator.Width(button.ActualWidth());
        }
    }

    void PagerControl::Navigate(int button)
    {
        Input::ICommand command{ nullptr };
        auto page = SelectedPageIndex();
        switch (button)
        {
        case 0: SelectedPageIndex(0); command = FirstButtonCommand(); break;
        case 1: SelectedPageIndex(std::max(0, page - 1)); command = PreviousButtonCommand(); break;
        case 2: if (page < INT32_MAX) SelectedPageIndex(page + 1); command = NextButtonCommand(); break;
        case 3: if (NumberOfPages() > 0) SelectedPageIndex(NumberOfPages() - 1); command = LastButtonCommand(); break;
        }
        if (command) command.Execute(nullptr);
    }

    void PagerControl::SelectionChanged(int32_t previous)
    {
        int page = SelectedPageIndex();
        if (page < 0) return SelectedPageIndex(0);
        if (NumberOfPages() > 0 && page >= NumberOfPages()) return SelectedPageIndex(NumberOfPages() - 1);
        Refresh();
        constexpr auto eventId = Automation::Peers::AutomationEvents::SelectionPatternOnInvalidated;
        if (auto current = peer.get(); current && Peer::ListenerExists(eventId)) current.RaiseAutomationEvent(eventId);
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::PagerControl, Controls::PagerControlSelectedIndexChangedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.PagerControl.SelectedIndexChanged", self().as<Controls::PagerControl>(),
            make<PagerControlSelectedIndexChangedEventArgs>(previous, page));
    }

    void PagerControl::replaced(Property const& key, Object const& old, Object const& value)
    {
        if (&key == &TemplateDescriptor)
        {
            Disconnect();
            m_defaultContent = false;
        }
        Control::replaced(key, old, value);
        if (!m_ready) return;
        if (&key == &SelectedPageIndexDescriptor) SelectionChanged(unbox_value<int32_t>(old));
        else if (&key == &NumberOfPagesDescriptor || &key == &DisplayModeDescriptor ||
            &key == &ButtonPanelAlwaysShowFirstLastPageIndexDescriptor)
        {
            if (NumberOfPages() >= 0 && SelectedPageIndex() > std::max(0, NumberOfPages() - 1))
                SelectedPageIndex(std::max(0, NumberOfPages() - 1));
            else Refresh();
        }
        else if (&key == &FirstButtonVisibilityDescriptor || &key == &PreviousButtonVisibilityDescriptor ||
            &key == &NextButtonVisibilityDescriptor || &key == &LastButtonVisibilityDescriptor) UpdateButtons();
    }

    PagerControl::Visual PagerControl::GetSelectedItem()
    {
        if (EffectiveMode() == Mode::ButtonPanel)
        {
            if (auto items = m_repeater.get(); items && m_selectedButton >= 0) return items.TryGetElement(m_selectedButton);
        }
        else if (EffectiveMode() == Mode::ComboBox)
        {
            if (auto combo = m_combo.get()) return combo.ContainerFromIndex(SelectedPageIndex()).try_as<Visual>();
        }
        else if (auto number = m_number.get()) return number;
        return nullptr;
    }

    PagerControl::Peer PagerControl::OnCreateAutomationPeer()
    {
        return Automation::Peers::PagerControlAutomationPeer(self().as<Controls::PagerControl>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    com_array<AutomationPeer::Provider> PagerControlAutomationPeer::GetSelection()
    {
        if (auto pager = Owner().try_as<Controls::PagerControl>())
            if (auto item = get_self<Controls::implementation::PagerControl>(pager)->GetSelectedItem())
                if (auto current = CreatePeerForElement(item)) return { ProviderFromPeer(current) };
        return {};
    }
}

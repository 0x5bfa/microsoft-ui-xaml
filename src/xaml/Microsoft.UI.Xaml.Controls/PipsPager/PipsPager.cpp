// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PipsPager/PipsPager.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PipsPagerAutomationPeer/PipsPagerAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/DataTemplate/DataTemplate.h"
#include "Controls.PipsPagerSelectedIndexChangedEventArgs.mux.g.h"
#include "Controls.PipsPagerTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using AP = Automation::AutomationProperties;

    PipsPager::PipsPager()
    {
        auto settings = make_self<PipsPagerTemplateSettings>();
        settings->initialize(PipsPagerTemplateSettings::PipsPagerItemsDescriptor, single_threaded_observable_vector<int32_t>());
        initialize(TemplateSettingsDescriptor, settings.as<Controls::PipsPagerTemplateSettings>());
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::PipsPager>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
    }

    PipsPager::~PipsPager()
    {
        try { Disconnect(); }
        catch (hresult_error const&) { /* The template may be disconnected during shutdown. */ }
    }

    PipsPager::Visual PipsPager::default_content()
    {
        m_defaultContent = true;
        Controls::StackPanel panel;
        get_self<Xaml::implementation::FrameworkElement>(panel.as<Element>())->scopeRoot = true;
        panel.Name(L"RootPanel");
        template_binding(panel, Controls::StackPanel::OrientationProperty(), OrientationProperty());
        template_binding(panel, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        auto navigation = [&](hstring const& name, Identifier const& style)
        {
            Button button;
            button.Name(name);
            button.Width(24);
            button.Height(24);
            template_binding(button, Element::StyleProperty(), style);
            panel.Children().Append(button);
        };
        navigation(L"PreviousPageButton", PreviousButtonStyleProperty());

        Viewer viewer;
        viewer.Name(L"PipsPagerScrollViewer");
        viewer.HorizontalScrollBarVisibility(ScrollBarVisibility::Hidden);
        viewer.VerticalScrollBarVisibility(ScrollBarVisibility::Hidden);
        viewer.HorizontalScrollMode(ScrollMode::Disabled);
        viewer.VerticalScrollMode(ScrollMode::Disabled);
        viewer.IsHorizontalScrollChainingEnabled(false);
        viewer.IsVerticalScrollChainingEnabled(false);
        Repeater repeater;
        repeater.Name(L"PipsPagerItemsRepeater");
        Xaml::DataTemplate item;
        get_self<Xaml::implementation::DataTemplate>(item)->build = []() -> Visual { return Controls::Button{}; };
        repeater.ItemTemplate(item);
        repeater.ItemsSource(TemplateSettings().PipsPagerItems());
        viewer.Content(repeater);
        viewer.ApplyTemplate();
        panel.Children().Append(viewer);
        navigation(L"NextPageButton", NextButtonStyleProperty());
        return panel;
    }

    void PipsPager::Disconnect()
    {
        m_previous.revoke();
        m_next.revoke();
        m_prepared.revoke();
        m_clearing.revoke();
        m_indexChanged.revoke();
        m_gettingFocus.revoke();
        m_bringPip.revoke();
        m_bringViewer.revoke();
        m_clicks.clear();
        if (auto repeater = m_repeater.get(); repeater && m_layoutToken)
            repeater.UnregisterPropertyChangedCallback(Repeater::LayoutProperty(), m_layoutToken);
        m_layoutToken = 0;
        RestoreLayoutVirtualization();
        m_repeater = nullptr;
        m_viewer = nullptr;
    }

    void PipsPager::OnApplyTemplate()
    {
        Disconnect();
        AP::SetName(self(), bar_resource(L"PipsPagerNameText", L"Pager"));
        auto weak = get_weak();
        for (bool next : { false, true })
        {
            if (auto button = GetTemplateChild(next ? L"NextPageButton" : L"PreviousPageButton").try_as<Button>())
            {
                auto label = next ? bar_resource(L"PipsPagerNextPageButtonText", L"Next Page") :
                    bar_resource(L"PipsPagerPreviousPageButtonText", L"Previous Page");
                AP::SetName(button, label);
                if (m_defaultContent) Controls::ToolTipService::SetToolTip(button, box_value(label));
                (next ? m_next : m_previous) = button.Click(auto_revoke, [weak, next](auto const&, auto const&)
                {
                    if (auto pager = weak.get()) pager->Navigate(next);
                });
            }
        }

        if (auto viewer = GetTemplateChild(L"PipsPagerScrollViewer").try_as<Viewer>())
        {
            m_viewer = viewer;
            m_bringViewer = viewer.BringIntoViewRequested(auto_revoke, [](auto const&, auto const& args)
            {
                args.Handled(true);
            });
        }
        if (auto repeater = GetTemplateChild(L"PipsPagerItemsRepeater").try_as<Repeater>())
        {
            m_repeater = repeater;
            m_prepared = repeater.ElementPrepared(auto_revoke, [weak](auto const&, auto const& args)
            {
                if (auto pager = weak.get()) pager->PreparePip(args.Element(), args.Index());
            });
            m_indexChanged = repeater.ElementIndexChanged(auto_revoke, [weak](auto const&, auto const& args)
            {
                if (auto pager = weak.get()) pager->PreparePip(args.Element(), args.NewIndex());
            });
            m_clearing = repeater.ElementClearing(auto_revoke, [weak](auto const&, auto const& args)
            {
                if (auto pager = weak.get()) pager->m_clicks.erase(winrt::get_abi(args.Element()));
            });
            m_gettingFocus = repeater.GettingFocus(auto_revoke, [weak](auto const&, Input::GettingFocusEventArgs const& args)
            {
                auto pager = weak.get();
                if (!pager) return;
                auto items = pager->m_repeater.get();
                auto old = args.OldFocusedElement().try_as<Visual>();
                if (!items || !old || items.GetElementIndex(old) >= 0) return;
                auto view = items.ItemsSourceView();
                auto index = pager->SelectedPageIndex();
                if (view && index >= 0 && index < view.Count() && args.TrySetNewFocusedElement(items.GetOrCreateElement(index)))
                    args.Handled(true);
            });
            m_bringPip = repeater.BringIntoViewRequested(auto_revoke, [weak](auto const&, auto const& args)
            {
                if (auto pager = weak.get())
                    if (std::isnan(pager->horizontal() ? args.HorizontalAlignmentRatio() : args.VerticalAlignmentRatio()))
                        args.Handled(true);
            });
            m_layoutToken = repeater.RegisterPropertyChangedCallback(Repeater::LayoutProperty(), [weak](auto const&, auto const&)
            {
                if (auto pager = weak.get()) pager->UpdateLayoutVirtualization();
            });
            UpdateLayoutVirtualization();
            if (auto view = repeater.ItemsSourceView())
                for (int i = 0; i < view.Count(); ++i)
                    if (auto item = repeater.TryGetElement(i)) PreparePip(item, i);
        }
        UpdatePipsItems();
        UpdateOrientation();
        OnSelectedPageIndexChanged(-1);
    }

    void PipsPager::RestoreLayoutVirtualization()
    {
#ifdef MUX_PRERELEASE
        if (auto layout = m_layout.get()) layout.IsVirtualizationEnabled(m_virtualizing);
#endif
        m_layout = nullptr;
    }

    void PipsPager::UpdateLayoutVirtualization()
    {
        RestoreLayoutVirtualization();
        if (auto repeater = m_repeater.get())
        {
            if (auto layout = repeater.Layout().try_as<Controls::StackLayout>())
            {
                m_layout = layout;
#ifdef MUX_PRERELEASE
                m_virtualizing = layout.IsVirtualizationEnabled();
                layout.IsVirtualizationEnabled(!wrap());
#endif
                if (m_defaultContent) layout.Orientation(Orientation());
            }
        }
    }

    void PipsPager::UpdatePipsItems()
    {
        auto items = TemplateSettings().PipsPagerItems();
        int32_t count = NumberOfPages();
        if (count == 0 || MaxVisiblePips() == 0)
        {
            items.Clear();
            return;
        }
        if (count < 0)
        {
            // Grow an unbounded list as the selected page approaches the end.
            int32_t size = static_cast<int32_t>(items.Size());
            int32_t current = std::min(SelectedPageIndex(), INT32_MAX - 1);
            count = std::max({ current + 1, MaxVisiblePips(), size });
            if (current == size - 1 && count == size && size < INT32_MAX) ++count;
        }
        while (items.Size() > static_cast<uint32_t>(count)) items.RemoveAtEnd();
        for (int32_t i = static_cast<int32_t>(items.Size()); i < count; ++i) items.Append(i + 1);
    }

    void PipsPager::PreparePip(Visual const& item, int32_t index)
    {
        if (auto pip = item.try_as<Element>()) ApplyStyle(pip, index == SelectedPageIndex());
        AP::SetName(item, bar_resource(L"PipsPagerPageText", L"Page") + L" " + to_hstring(index + 1));
        AP::SetPositionInSet(item, index + 1);
        AP::SetSizeOfSet(item, NumberOfPages());
        if (auto button = item.try_as<Primitives::ButtonBase>())
        {
            m_clicks[winrt::get_abi(item)] = button.Click(auto_revoke, [weak = get_weak()](Object const& sender, auto const&)
            {
                if (auto pager = weak.get())
                    if (auto items = pager->m_repeater.get())
                        if (auto index = items.GetElementIndex(sender.as<Visual>()); index >= 0) pager->SelectedPageIndex(index);
            });
        }
    }

    void PipsPager::ApplyStyle(Element const& item, bool selected)
    {
        auto style = selected ? SelectedPipStyle() : NormalPipStyle();
        item.Style(style);
        if (m_defaultContent)
        {
            if (!style)
            {
                item.Width(horizontal() ? 12 : 24);
                item.Height(horizontal() ? 24 : 12);
                item.as<Button>().Content(box_value(hstring(selected ? L"\x25CF" : L"\x25CB")));
            }
            else
            {
                item.ClearValue(Element::WidthProperty());
                item.ClearValue(Element::HeightProperty());
                item.ClearValue(Controls::ContentControl::ContentProperty());
            }
        }
        if (auto control = item.try_as<Controls::Control>())
        {
            control.ApplyTemplate();
            Xaml::VisualStateManager::GoToState(control, horizontal() ? L"HorizontalOrientation" : L"VerticalOrientation", false);
        }
    }

    PipsPager::Size PipsPager::GetDesiredPipSize(bool selected)
    {
        if (auto repeater = m_repeater.get())
            if (auto blueprint = repeater.ItemTemplate().try_as<Xaml::DataTemplate>())
                if (auto item = blueprint.LoadContent().try_as<Element>())
                {
                    ApplyStyle(item, selected);
                    item.Measure({ INFINITY, INFINITY });
                    return item.DesiredSize();
                }
        return {};
    }

    void PipsPager::UpdateOrientation()
    {
        go_to_state(horizontal() ? L"HorizontalOrientationView" : L"VerticalOrientationView", false);
        if (m_defaultContent)
        {
            if (auto layout = m_layout.get()) layout.Orientation(Orientation());
            for (bool next : { false, true })
            {
                auto button = GetTemplateChild(next ? L"NextPageButton" : L"PreviousPageButton").as<Button>();
                button.Content(box_value(hstring(horizontal() ? (next ? L"\x203A" : L"\x2039") : (next ? L"\x2304" : L"\x2303"))));
                using Placement = Primitives::PlacementMode;
                Controls::ToolTipService::SetPlacement(button, horizontal() ? (next ? Placement::Right : Placement::Left) :
                    (next ? Placement::Bottom : Placement::Top));
            }
        }
        if (auto repeater = m_repeater.get())
            if (auto view = repeater.ItemsSourceView())
                for (int i = 0; i < view.Count(); ++i)
                    if (auto pip = repeater.TryGetElement(i).try_as<Element>())
                    {
                        ApplyStyle(pip, i == SelectedPageIndex());
                        AP::SetSizeOfSet(pip, NumberOfPages());
                    }
        if (auto viewer = m_viewer.get())
        {
            auto normal = GetDesiredPipSize(false);
            auto selected = GetDesiredPipSize(true);
            int count = std::max(0, MaxVisiblePips());
            if (NumberOfPages() >= 0) count = std::min(count, NumberOfPages());
            auto extent = [count](double size, double active) { return count ? size * (count - 1) + active : 0.0; };
            viewer.MaxWidth(horizontal() ? extent(normal.Width, selected.Width) : std::max(normal.Width, selected.Width));
            viewer.MaxHeight(horizontal() ? std::max(normal.Height, selected.Height) : extent(normal.Height, selected.Height));
        }
    }

    void PipsPager::UpdateSelectedPip(int32_t previous)
    {
        if (MaxVisiblePips() <= 0 || !NumberOfPages()) return;
        auto repeater = m_repeater.get();
        if (!repeater) return;
        auto view = repeater.ItemsSourceView();
        int index = SelectedPageIndex();
        if (!view || index < 0 || index >= view.Count()) return;
        if (auto old = repeater.TryGetElement(previous).try_as<Element>()) ApplyStyle(old, false);
        auto item = repeater.TryGetElement(index);
        if (!item && repeater.Layout()) item = repeater.GetOrCreateElement(index);
        if (auto selected = item.try_as<Element>())
        {
            ApplyStyle(selected, true);
            Xaml::BringIntoViewOptions options;
            if (horizontal()) options.HorizontalAlignmentRatio(0.5);
            else options.VerticalAlignmentRatio(0.5);
            options.AnimationDesired(true);
            selected.StartBringIntoView(options);
        }
    }

    void PipsPager::OnSelectedPageIndexChanged(int32_t previous)
    {
        int index = SelectedPageIndex();
        int count = NumberOfPages();
        if (index < 0) return SelectedPageIndex(0);
        if (count > 0 && index >= count) return SelectedPageIndex(count - 1);
        constexpr auto eventId = Automation::Peers::AutomationEvents::SelectionPatternOnInvalidated;
        if (auto current = peer.get(); current && Peer::ListenerExists(eventId)) current.RaiseAutomationEvent(eventId);
        if (count < 0) UpdatePipsItems();
        UpdateSelectedPip(previous);
        UpdateNavigationButtonVisualStates();
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::PipsPager, Controls::PipsPagerSelectedIndexChangedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.PipsPager.SelectedIndexChanged", self().as<Controls::PipsPager>(),
            make<PipsPagerSelectedIndexChangedEventArgs>());
    }

    void PipsPager::UpdateNavigationButtonVisualStates()
    {
        if (!applied) return;
        for (bool next : { false, true })
        {
            auto visibility = next ? NextButtonVisibility() : PreviousButtonVisibility();
            bool collapsed = visibility == PipsPagerButtonVisibility::Collapsed;
            int count = NumberOfPages();
            bool edge = next ? count > 0 && SelectedPageIndex() == count - 1 : SelectedPageIndex() == 0;
            bool enabled = !collapsed && (!edge || (wrap() && count > 1)) && count != 0 && MaxVisiblePips() > 0;
            bool show = enabled && (visibility == PipsPagerButtonVisibility::Visible || m_pointerOver || m_focused);
            hstring prefix = next ? L"NextPageButton" : L"PreviousPageButton";
            go_to_state(prefix + (collapsed ? L"Collapsed" : show ? L"Visible" : L"Hidden"), false);
            go_to_state(prefix + (enabled ? L"Enabled" : L"Disabled"), false);
            if (m_defaultContent)
            {
                auto button = GetTemplateChild(prefix).as<Button>();
                button.Visibility(collapsed ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
                button.Opacity(show ? 1 : 0);
                button.IsEnabled(enabled);
            }
        }
    }

    void PipsPager::Navigate(bool next)
    {
        int count = NumberOfPages(), index = SelectedPageIndex();
        if (count == 0 || count == 1) return;
        if (!next) SelectedPageIndex(index == 0 && wrap() && count > 0 ? count - 1 : std::max(0, index - 1));
        else if (count > 0 && index == count - 1) SelectedPageIndex(wrap() ? 0 : index);
        else if (index < INT32_MAX) SelectedPageIndex(index + 1);
    }

    void PipsPager::replaced(Property const& key, Object const& old, Object const& value)
    {
        if (&key == &TemplateDescriptor)
        {
            Disconnect();
            m_defaultContent = false;
        }
        Control::replaced(key, old, value);
        if (!applied) return;
        if (&key == &SelectedPageIndexDescriptor) OnSelectedPageIndexChanged(unbox_value<int32_t>(old));
        else if (&key == &NumberOfPagesDescriptor || &key == &MaxVisiblePipsDescriptor ||
            &key == &OrientationDescriptor || &key == &NormalPipStyleDescriptor || &key == &SelectedPipStyleDescriptor)
        {
            if (&key == &NumberOfPagesDescriptor || &key == &MaxVisiblePipsDescriptor) UpdatePipsItems();
            UpdateOrientation();
            if (&key == &NumberOfPagesDescriptor && NumberOfPages() >= 0 && SelectedPageIndex() >= NumberOfPages())
                SelectedPageIndex(std::max(0, NumberOfPages() - 1));
            else UpdateSelectedPip(-1);
            UpdateNavigationButtonVisualStates();
        }
        else if (&key == &WrapModeDescriptor || &key == &PreviousButtonVisibilityDescriptor || &key == &NextButtonVisibilityDescriptor)
        {
            if (&key == &WrapModeDescriptor) UpdateLayoutVirtualization();
            UpdateNavigationButtonVisualStates();
        }
    }

    void PipsPager::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = winrt::Windows::System::VirtualKey;
        using Direction = Input::FocusNavigationDirection;
        auto key = args.Key();
        bool next = key == Key::Right || key == Key::Down;
        if (auto xamlRoot = XamlRoot(); xamlRoot && (next || key == Key::Left || key == Key::Up))
        {
            Input::FindNextElementOptions options;
            options.SearchRoot(xamlRoot.Content());
            Input::FocusManager::TryMoveFocus(horizontal() ? (next ? Direction::Right : Direction::Left) :
                (next ? Direction::Down : Direction::Up), options);
            args.Handled(true);
        }
        Control::OnKeyDown(args);
    }

    void PipsPager::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        if (auto button = args.OriginalSource().try_as<Button>())
        {
            m_focused = button.FocusState() != Xaml::FocusState::Pointer;
            UpdateNavigationButtonVisualStates();
        }
    }

    void PipsPager::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        m_focused = false;
        UpdateNavigationButtonVisualStates();
    }

    void PipsPager::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        m_pointerOver = true;
        UpdateNavigationButtonVisualStates();
    }

    void PipsPager::OnPointerExited(Input::PointerRoutedEventArgs const& args)
    {
        auto point = args.GetCurrentPoint(self()).Position();
        if (point.X < 1 || point.X > ActualWidth() - 1 || point.Y < 1 || point.Y > ActualHeight() - 1)
            OnPointerCanceled(args);
        else args.Handled(true);
    }

    void PipsPager::OnPointerCanceled(Input::PointerRoutedEventArgs const&)
    {
        m_pointerOver = false;
        UpdateNavigationButtonVisualStates();
    }

    PipsPager::Visual PipsPager::GetSelectedItem()
    {
        auto items = m_repeater.get();
        return items ? items.TryGetElement(SelectedPageIndex()) : nullptr;
    }

    PipsPager::Peer PipsPager::OnCreateAutomationPeer()
    {
        return Automation::Peers::PipsPagerAutomationPeer(self().as<Controls::PipsPager>());
    }

    int32_t PipsPager::DefaultNumberOfPages() { return -1; }

    int32_t PipsPager::DefaultMaxVisiblePips() { return 5; }

    Controls::Orientation PipsPager::DefaultOrientation() { return Controls::Orientation::Horizontal; }

    PipsPagerButtonVisibility PipsPager::DefaultPreviousButtonVisibility() { return PipsPagerButtonVisibility::Collapsed; }

    PipsPagerButtonVisibility PipsPager::DefaultNextButtonVisibility() { return PipsPagerButtonVisibility::Collapsed; }

    bool PipsPager::horizontal() { return Orientation() == Controls::Orientation::Horizontal; }

    bool PipsPager::wrap() { return WrapMode() == PipsPagerWrapMode::Wrap; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_PIPSPAGER
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PipsPagerAutomationPeer/PipsPagerAutomationPeer.cpp"
#undef WINUI_XAML_PIPSPAGER
}

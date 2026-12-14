// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Hub/Hub.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/HubSection/HubSection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/HubSectionCollection/HubSectionCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Hub/HubSectionHeaderClickEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Hub/SectionsInViewChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Data/CollectionViewSource/ViewList.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/HubAutomationPeer/HubAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/HubSectionAutomationPeer/HubSectionAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace views = Data::implementation::views;
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;
        using HeaderList = views::ViewList<mux::runtime::Object>;

        Hub::Vector read_only(Hub::List const& values)
        {
            auto result = make_self<views::ViewList<Controls::HubSection>>();
            result->assign(values);
            return result.as<Hub::Vector>();
        }

        HubSection& implementation_of(Controls::HubSection const& section)
        {
            return *get_self<HubSection>(section);
        }
    }

    Hub::Hub()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::Hub>())));
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(PaddingDescriptor, box_value(Xaml::Thickness{ 12, 12, 12, 0 }));
        m_headers.set(make<HeaderList>());
        m_visible.set(read_only({}));
    }

    Hub::Vector Hub::Sections()
    {
        if (!m_sections.get())
        {
            auto items = make_self<HubSectionCollection>();
            items->validate = [weak = get_weak()](List const& old, List const& next)
            {
                auto owner = weak.get();
                std::set<void*> seen;
                for (auto const& section : next)
                {
                    if (!section || !seen.insert(winrt::get_abi(section)).second)
                        throw hresult_invalid_argument(L"A HubSection can occur only once in a Hub.");
                    if (!owner || std::find(old.begin(), old.end(), section) != old.end()) continue;
                    if (implementation_of(section).ParentHub()) throw hresult_invalid_argument();
                    owner->validate_child(section);
                }
            };
            items->changed = [weak = get_weak()](List const& old, List const& next)
            {
                if (auto owner = weak.get()) owner->SectionsChanged(old, next);
            };
            m_sections.set(items.as<Vector>());
        }
        return m_sections.get();
    }

    void Hub::SectionsChanged(List const& old, List const& next)
    {
        auto hub = self().as<Controls::Hub>();
        auto panel = m_panel.get();
        auto headers = SectionHeaders();
        auto storage = get_self<HeaderList>(headers);
        // Keep the common prefix and suffix in place so that an edit does
        // not unload and reload unaffected sections or their content.
        size_t first{}, suffix{};
        while (first < old.size() && first < next.size() && old[first] == next[first]) ++first;
        while (first + suffix < old.size() && first + suffix < next.size() &&
            old[old.size() - 1 - suffix] == next[next.size() - 1 - suffix]) ++suffix;
        auto removed = old.size() - first - suffix;
        auto inserted = next.size() - first - suffix;
        for (size_t i = 0; i < removed; ++i)
        {
            implementation_of(old[first + i]).ParentHub(nullptr);
            if (panel) panel.Children().RemoveAt(static_cast<uint32_t>(first));
        }
        for (size_t i = 0; i < inserted; ++i)
        {
            auto& item = next[first + i];
            implementation_of(item).ParentHub(hub);
            if (panel) panel.Children().InsertAt(static_cast<uint32_t>(first + i), item);
        }
        if (next.empty() || removed > 1 || inserted > 1)
        {
            std::vector<Object> values;
            for (auto const& item : next) values.push_back(item.Header());
            storage->assign(values);
            storage->notify(Change::Reset, 0);
        }
        else
        {
            auto index = static_cast<uint32_t>(first);
            views::Failure failure;
            if (removed) failure.attempt([&] { storage->edit(Change::ItemRemoved, index); });
            if (inserted) failure.attempt([&] { storage->edit(Change::ItemInserted, index, next[first].Header()); });
            failure.check();
        }
        InvalidateMeasure();
    }

    void Hub::HeaderChanged(Section const& section)
    {
        uint32_t index{};
        if (!Sections().IndexOf(section, index)) return;
        auto headers = SectionHeaders();
        auto storage = get_self<HeaderList>(headers);
        views::Failure failure;
        failure.attempt([&] { storage->edit(Change::ItemRemoved, index); });
        failure.attempt([&] { storage->edit(Change::ItemInserted, index, section.Header()); });
        failure.check();
    }

    void Hub::HeaderClicked(Section const& section)
    {
        raise<Controls::HubSectionHeaderClickEventHandler>(L"Microsoft.UI.Xaml.Controls.Hub.SectionHeaderClick",
            self(), make<HubSectionHeaderClickEventArgs>(section));
    }

    Hub::Visual Hub::default_content()
    {
        m_defaultContent = true;
        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        template_binding(grid, Controls::Grid::BorderBrushProperty(), BorderBrushProperty());
        template_binding(grid, Controls::Grid::BorderThicknessProperty(), BorderThicknessProperty());
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            grid.RowDefinitions().Append(row);
        }
        Controls::ScrollViewer scroll;
        scroll.Name(L"ScrollViewer");
        scroll.HorizontalSnapPointsAlignment(Primitives::SnapPointsAlignment::Near);
        scroll.VerticalSnapPointsAlignment(Primitives::SnapPointsAlignment::Near);
        scroll.HorizontalSnapPointsType(SnapPointsType::OptionalSingle);
        scroll.VerticalSnapPointsType(SnapPointsType::OptionalSingle);
        scroll.ZoomMode(Controls::ZoomMode::Disabled);
        Controls::ItemsStackPanel panel;
        panel.Name(L"Panel");
        panel.CacheLength(20);
        template_binding(panel, Controls::ItemsStackPanel::OrientationProperty(), OrientationProperty());
        scroll.Content(panel);
        scroll.ApplyTemplate();
        grid.Children().Append(scroll);
        Controls::Border host;
        host.Name(L"HeaderHost");
        template_binding(host, Controls::Border::PaddingProperty(), PaddingProperty());
        Controls::ContentPresenter header;
        header.FontSize(34);
        header.SetThemeResourceBinding(Controls::ContentPresenter::FontSizeProperty(), L"HubHeaderThemeFontSize");
        template_binding(header, Element::HorizontalAlignmentProperty(), HorizontalContentAlignmentProperty());
        template_binding(header, Controls::ContentPresenter::ForegroundProperty(), ForegroundProperty());
        template_binding(header, Controls::ContentPresenter::ContentTemplateProperty(), HeaderTemplateProperty());
        template_binding(header, Controls::ContentPresenter::ContentProperty(), HeaderProperty());
        host.Child(header);
        grid.Children().Append(host);
        return grid;
    }

    void Hub::Disconnect()
    {
        m_loaded.revoke();
        m_unloaded.revoke();
        m_size.revoke();
        m_layout.revoke();
        m_viewChanged.revoke();
        m_panelLoaded = m_layoutReady = false;
        if (auto panel = m_panel.get()) panel.Children().Clear();
        m_panel = nullptr;
        m_viewer = nullptr;
        m_header = nullptr;
    }

    void Hub::OnApplyTemplate()
    {
        Disconnect();
        auto weak = get_weak();
        if (auto header = GetTemplateChild(L"HeaderHost").try_as<Element>())
        {
            m_header = header;
            m_size = header.SizeChanged(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto hub = weak.get()) hub->RefreshHeaders();
            });
        }
        if (auto viewer = GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>())
        {
            m_viewer = viewer;
            m_viewChanged = viewer.ViewChanged(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto hub = weak.get()) hub->UpdateVisible();
            });
        }
        if (auto panel = GetTemplateChild(L"Panel").try_as<Controls::Panel>())
        {
            if (panel.try_as<Controls::WrapGrid>() || panel.try_as<Controls::VariableSizedWrapGrid>() ||
                panel.try_as<Primitives::CarouselPanel>() || panel.try_as<Controls::VirtualizingStackPanel>())
                throw hresult_error(E_FAIL, L"The panel is not supported by Hub.");
            m_panel = panel;
            for (auto const& section : Sections()) panel.Children().Append(section);
            m_loaded = panel.Loaded(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto hub = weak.get(); hub && hub->m_layoutReady) hub->PanelLoaded();
            });
            m_unloaded = panel.Unloaded(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto hub = weak.get()) hub->m_panelLoaded = hub->m_layoutReady = false;
            });
            // The panel can already be connected before the first measure.
            // Apply the initial offset only after ScrollViewer has its extent.
            m_layout = element().LayoutUpdated(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto hub = weak.get())
                {
                    hub->m_layoutReady = true;
                    if (hub->m_panelLoaded) hub->UpdateVisible();
                    else if (auto current = hub->m_panel.get(); current && current.IsLoaded()) hub->PanelLoaded();
                }
            });
        }
        RefreshHeaders();
    }

    void Hub::PanelLoaded()
    {
        if (std::exchange(m_panelLoaded, true)) return;
        auto pending = m_pending.get();
        m_pending.set(nullptr);
        auto sections = Sections();
        uint32_t index{};
        if (pending && sections.IndexOf(pending, index)) ScrollToSection(pending);
        else if (DefaultSectionIndex() >= 0)
        {
            index = static_cast<uint32_t>(DefaultSectionIndex());
            if (index >= sections.Size()) throw hresult_invalid_argument(L"DefaultSectionIndex is outside the Hub section collection.");
            auto section = sections.GetAt(index);
            ScrollToSection(section);
            implementation_of(section).TakeFocus(Xaml::FocusState::Pointer, false);
        }
        UpdateVisible();
    }

    void Hub::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            Disconnect();
            m_defaultContent = false;
        }
        Control::replaced(key, old, next);
        if (&key == &OrientationDescriptor || &key == &HeaderDescriptor || &key == &HeaderTemplateDescriptor)
            update_state(true);
        if (&key == &OrientationDescriptor || &key == &SemanticZoomOwnerDescriptor) RefreshHeaders();
    }

    void Hub::update_state(bool transitions)
    {
        if (!applied) return;
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        go_to_state(vertical ? L"Vertical" : L"Horizontal", transitions);
        if (auto header = m_header.get()) header.IsHitTestVisible(HeaderTemplate() || !Header() || Header().try_as<Visual>());
        if (auto scroll = m_viewer.get(); m_defaultContent && scroll)
        {
            scroll.HorizontalScrollMode(vertical ? ScrollMode::Disabled : ScrollMode::Auto);
            scroll.HorizontalScrollBarVisibility(vertical ? ScrollBarVisibility::Hidden : ScrollBarVisibility::Auto);
            scroll.VerticalScrollMode(vertical ? ScrollMode::Auto : ScrollMode::Disabled);
            scroll.VerticalScrollBarVisibility(vertical ? ScrollBarVisibility::Auto : ScrollBarVisibility::Disabled);
            Controls::Grid::SetRow(scroll, vertical ? 1 : 0);
            Controls::Grid::SetRowSpan(scroll, vertical ? 1 : 2);
            scroll.Margin({ 0, vertical ? 20.0 : 0.0, 0, 0 });
        }
    }

    double Hub::HeaderHeight()
    {
        auto host = m_header.get();
        return host && Orientation() == Controls::Orientation::Horizontal ? host.ActualHeight() : 0;
    }

    void Hub::RefreshHeaders()
    {
        for (auto const& section : Sections()) implementation_of(section).RefreshHeader();
    }

    void Hub::ScrollToSection(Section const& section)
    {
        ++m_request;
        if (!m_panelLoaded)
        {
            m_pending.set(section);
            return;
        }
        uint32_t index{};
        if (!section || !Sections().IndexOf(section, index)) return;
        auto scroll = m_viewer.get();
        auto panel = m_panel.get();
        if (!panel || !scroll) return;
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        double offset{};
        if (auto stack = panel.try_as<Controls::StackPanel>())
        {
            vertical = stack.Orientation() == Controls::Orientation::Vertical;
            auto sections = Sections();
            for (uint32_t i = 0; i < index; ++i)
            {
                auto size = sections.GetAt(i).DesiredSize();
                offset += (vertical ? size.Height : size.Width) + stack.Spacing();
            }
        }
        else
        {
            if (auto stack = panel.try_as<Controls::ItemsStackPanel>()) vertical = stack.Orientation() == Controls::Orientation::Vertical;
            if (auto wrap = panel.try_as<Controls::ItemsWrapGrid>()) vertical = wrap.Orientation() == Controls::Orientation::Horizontal;
            auto point = section.TransformToVisual(panel).TransformPoint({ 0, 0 });
            offset = vertical ? point.Y : point.X;
        }
        if (vertical) scroll.ChangeView(nullptr, offset, nullptr, true);
        else scroll.ChangeView(offset, nullptr, nullptr, true);
    }

    void Hub::UpdateVisible()
    {
        if (!m_panelLoaded || m_zooming) return;
        auto panel = m_panel.get();
        if (!panel) return;
        int first = -1, last = -1;
        if (auto stack = panel.try_as<Controls::ItemsStackPanel>())
        {
            first = stack.FirstVisibleIndex();
            last = stack.LastVisibleIndex();
        }
        else if (auto wrap = panel.try_as<Controls::ItemsWrapGrid>())
        {
            first = wrap.FirstVisibleIndex();
            last = wrap.LastVisibleIndex();
        }
        List current;
        auto sections = Sections();
        for (int i = first; i >= 0 && i <= last && static_cast<uint32_t>(i) < sections.Size(); ++i)
            current.push_back(sections.GetAt(i));
        if (auto viewer = m_viewer.get(); viewer && !current.empty())
        {
            auto offset = viewer.HorizontalOffset();
            auto start = std::find_if(current.begin(), current.end(), [&](Section const& section)
            {
                return section.ActualWidth() > offset;
            });
            std::rotate(current.begin(), start, current.end());
        }
        auto previous = SectionsInView();
        List removed, added;
        bool reordered = previous.Size() != current.size();
        for (auto const& item : previous)
            if (std::find(current.begin(), current.end(), item) == current.end()) removed.push_back(item);
        for (uint32_t i = 0; i < current.size(); ++i)
        {
            uint32_t index{};
            if (!previous.IndexOf(current[i], index)) added.push_back(current[i]);
            if (index != i) reordered = true;
        }
        if (!reordered && added.empty() && removed.empty()) return;
        m_visible.set(read_only(current));
        if (!added.empty() || !removed.empty())
            raise<Controls::SectionsInViewChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Hub.SectionsInViewChanged",
                self(), make<SectionsInViewChangedEventArgs>(read_only(added), read_only(removed)));
    }

    bool Hub::Navigate(Section const& section, winrt::Windows::System::VirtualKey key)
    {
        using Key = winrt::Windows::System::VirtualKey;
        bool horizontal = Orientation() == Controls::Orientation::Horizontal;
        int step{};
        if (key == Key::PageDown || (!horizontal && key == Key::Down)) step = 1;
        else if (key == Key::PageUp || (!horizontal && key == Key::Up)) step = -1;
        else if (horizontal && (key == Key::Left || key == Key::Right))
            step = (key == Key::Right) == (FlowDirection() == Xaml::FlowDirection::LeftToRight) ? 1 : -1;
        if (!step) return false;
        auto sections = Sections();
        uint32_t index{};
        if (!sections.IndexOf(section, index)) return false;
        for (int i = static_cast<int>(index) + step; i >= 0 && static_cast<uint32_t>(i) < sections.Size(); i += step)
            if (implementation_of(sections.GetAt(i)).FocusHeader(Xaml::FocusState::Keyboard)) return true;
        return false;
    }

    Hub::Section Hub::Resolve(Object const& value)
    {
        if (!value) return nullptr;
        for (auto const& section : Sections())
            if (section == value || mux::runtime::same_item(section.Header(), value)) return section;
        return nullptr;
    }

    void Hub::InitializeViewChange()
    {
        m_zooming = true;
        m_focus = Xaml::FocusState::Programmatic;
        m_transferFocus = false;
        if (auto xamlRoot = XamlRoot())
        {
            auto focus = Input::FocusManager::GetFocusedElement(xamlRoot).try_as<Visual>();
            if (focus && focus.FocusState() != Xaml::FocusState::Unfocused) m_focus = focus.FocusState();
            auto zoom = SemanticZoomOwner();
            for (auto current = focus; current && zoom; current = node(current).visual_parent())
                if (current == zoom)
                {
                    m_transferFocus = true;
                    break;
                }
        }
        if (auto scroll = m_viewer.get())
            Xaml::VisualStateManager::GoToState(scroll, L"NoIndicator", false);
    }

    void Hub::CompleteViewChange()
    {
        m_zooming = false;
        UpdateVisible();
        InvalidateMeasure();
    }

    void Hub::MakeVisible(Location const& item)
    {
        if (!item) throw hresult_invalid_argument();
        if (auto section = Resolve(item.Item())) ScrollToSection(section);
        else if (auto scroll = m_viewer.get())
        {
            auto rect = item.Bounds();
            scroll.ChangeView(double(rect.X), double(rect.Y), nullptr, true);
        }
    }

    void Hub::StartViewChangeFrom(Location const& source, Location const& destination)
    {
        if (!source || !destination) throw hresult_invalid_argument();
        auto section = Resolve(source.Item());
        if (!source.Item())
        {
            auto rect = source.Bounds();
            double distance = INFINITY;
            bool vertical = Orientation() == Controls::Orientation::Vertical;
            for (auto const& candidate : Sections())
            {
                auto box = candidate.TransformToVisual(self()).TransformBounds({ 0, 0,
                    static_cast<float>(candidate.ActualWidth()), static_cast<float>(candidate.ActualHeight()) });
                double delta = vertical ? rect.Y - box.Y : rect.X - box.X;
                auto gap = std::max({ -delta, 0.0, delta - (vertical ? box.Height : box.Width) });
                if (gap < distance)
                {
                    distance = gap;
                    section = candidate;
                }
            }
            if (section) source.Item(section);
        }
        if (section)
        {
            source.Bounds(section.TransformToVisual(self()).TransformBounds({ 0, 0,
                static_cast<float>(section.ActualWidth()), static_cast<float>(section.ActualHeight()) }));
            if (!destination.Item()) destination.Item(section.Header());
        }
    }

    void Hub::StartViewChangeTo(Location const& source, Location const& destination)
    {
        if (!source || !destination) throw hresult_invalid_argument();
        if (auto section = Resolve(destination.Item() ? destination.Item() : source.Item())) destination.Item(section);
    }

    void Hub::CompleteViewChangeFrom(Location const& source, Location const& destination)
    {
        if (!source || !destination) throw hresult_invalid_argument();
        ++m_request;
        m_pending.set(nullptr);
    }

    void Hub::CompleteViewChangeTo(Location const& source, Location const& destination)
    {
        if (!source || !destination) throw hresult_invalid_argument();
        auto section = Resolve(destination.Item());
        if (!section && m_transferFocus && Sections().Size()) section = Sections().GetAt(0);
        if (!section) return;
        if (m_transferFocus) TransferFocus(section);
        else ScrollToSection(section);
    }

    void Hub::TransferFocus(Section const& section)
    {
        auto sections = Sections();
        uint32_t index{};
        if (!sections.IndexOf(section, index)) return;
        bool found{};
        for (uint32_t i = index; !found && i < sections.Size(); ++i)
            found = implementation_of(sections.GetAt(i)).TakeFocus(m_focus, false);
        for (uint32_t i = index; !found && i > 0; --i)
            found = implementation_of(sections.GetAt(i - 1)).TakeFocus(m_focus, true);
        if (!found) Focus(m_focus);
        ScheduleScroll(section);
    }

    void Hub::ScheduleScroll(Section const& section)
    {
        // Bring the destination back to the leading edge after the focus
        // manager has processed its own bring-into-view request.
        auto request = ++m_request;
        auto queue = DispatcherQueue();
        if (!queue || !queue.TryEnqueue([weak = get_weak(), target = make_weak(section), request]
        {
            if (auto hub = weak.get(); hub && hub->m_request == request)
                if (auto item = target.get()) hub->ScrollToSection(item);
        })) ScrollToSection(section);
    }

    Hub::Peer Hub::OnCreateAutomationPeer()
    {
        return Automation::Peers::HubAutomationPeer(self().as<Controls::Hub>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    namespace
    {
        using Node = Xaml::implementation::UIElement;
        using PeersList = collections::IVector<Peers::AutomationPeer>;

        void AppendChildPeers(Xaml::UIElement const& element, PeersList const& result)
        {
            if (!element) return;
            for (auto const& child : Node::node(element).children())
            {
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(child)) result.Append(peer);
                else AppendChildPeers(child, result);
            }
        }
    }

    hstring HubAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty())
            if (auto hub = Owner().try_as<Controls::Hub>()) name = unbox_value_or<hstring>(hub.Header(), L"");
        return name;
    }

    PeersList HubAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto hub = Owner().try_as<Controls::Hub>())
        {
            auto control = get_self<Controls::implementation::Hub>(hub);
            AppendChildPeers(control->GetTemplateChild(L"HeaderHost").try_as<Xaml::UIElement>(), result);
            AppendChildPeers(control->GetTemplateChild(L"Panel").try_as<Xaml::UIElement>(), result);
        }
        return result;
    }

    AutomationPeer::Object HubAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Scroll)
        {
            if (auto hub = Owner().try_as<Controls::Hub>())
            {
                auto control = get_self<Controls::implementation::Hub>(hub);
                if (auto viewer = control->GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>())
                    if (auto scroll = CreatePeerForElement(viewer))
                        if (auto provider = scroll.try_as<Automation::Provider::IScrollProvider>())
                        {
                            scroll.EventsSource(get_strong().as<Peer>());
                            return provider;
                        }
            }
            return nullptr;
        }
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    hstring HubSectionAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty())
            if (auto section = Owner().try_as<Controls::HubSection>()) name = unbox_value_or<hstring>(section.Header(), L"");
        return name;
    }

    PeersList HubSectionAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto section = Owner().try_as<Controls::HubSection>())
        {
            auto control = get_self<Controls::implementation::HubSection>(section);
            if (section.IsHeaderInteractive())
            {
                for (auto name : { L"HeaderButton", L"SeeMoreButton" })
                    if (auto button = control->GetTemplateChild(name).try_as<Controls::Button>())
                        if (auto child = CreatePeerForElement(button)) result.Append(child);
            }
            else AppendChildPeers(control->GetTemplateChild(L"HeaderButton").try_as<Xaml::UIElement>(), result);
            AppendChildPeers(control->GetTemplateChild(L"ContentPresenter").try_as<Xaml::UIElement>(), result);
        }
        return result;
    }

    AutomationPeer::Object HubSectionAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ScrollItem) return get_strong().as<Automation::Provider::IScrollItemProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    void HubSectionAutomationPeer::ScrollIntoView()
    {
        if (auto section = Owner().try_as<Controls::HubSection>())
            if (auto hub = get_self<Controls::implementation::HubSection>(section)->ParentHub())
                hub.ScrollToSection(section);
    }
}

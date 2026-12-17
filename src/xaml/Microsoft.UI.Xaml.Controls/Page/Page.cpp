// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "Page.h"
#include <winrt/Windows.UI.ViewManagement.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Page::Page()
    {
        // Register for the same deferred Loaded pass as application handlers.
        Loaded([](Object const& sender, Xaml::RoutedEventArgs const&)
        {
            auto page = get_self<Page>(sender.as<Controls::Page>());
            page->validate_swap_chain();
            page->focus_content();
        });
    }

    void Page::prepare_navigation(Controls::Frame const& frame, std::function<void()> remove)
    {
        evict = std::move(remove);
        update(FrameDescriptor, Source::Inherited, frame);
    }

    void Page::NavigationCacheMode(CacheMode value)
    {
        tracking.check_thread();
        if (cacheMode == value) return;
        cacheMode = value;
        // Caching is decided when loading the page. Disabling it later also
        // evicts a page that is no longer the frame's current content.
        if (value == CacheMode::Disabled && evict) evict();
    }

    Page::Object Page::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return UserControl::initial(key);
    }

    void Page::focus_content()
    {
        auto owner = host();
        if (!owner || owner->focused.get() || !owner->overlays.empty()) return;
        if (owner->composition)
        {
            auto island = owner->root.ContentIsland();
            if (!island || !UI::Input::InputFocusController::GetForIsland(island).HasFocus()) return;
        }
        else if (owner->window && GetFocus() != owner->window) return;

        std::set<Visual> visited;
        auto focusFirst = [&](auto&& visit, Visual const& item) -> bool
        {
            if (!item || !visited.insert(item).second || item.Visibility() != Xaml::Visibility::Visible ||
                !node(item).enabled()) return false;
            if (item.IsTabStop() && item.Focus(Xaml::FocusState::Programmatic)) return true;
            Visuals ordered;
            if (auto range = node(item).tab_children())
                for (auto const& child : range)
                    if (auto value = child.try_as<Visual>()) ordered.push_back(value);
            std::stable_sort(ordered.begin(), ordered.end(), [](auto const& a, auto const& b)
            {
                return a.TabIndex() < b.TabIndex();
            });
            for (auto const& child : ordered)
                if (visit(visit, child)) return true;
            return false;
        };
        focusFirst(focusFirst, self());
    }

    // The background swap chain occupies the entire root. Page properties
    // that would transform, clip or resize it cannot be applied to this child.
    static constexpr Property const* swapChainRestrictions[] = {
        &Page::ClipDescriptor, &Page::OpacityDescriptor, &Page::RenderTransformDescriptor,
        &Page::ProjectionDescriptor, &Page::RenderTransformOriginDescriptor,
        &Page::WidthDescriptor, &Page::HeightDescriptor, &Page::MinWidthDescriptor,
        &Page::MaxWidthDescriptor, &Page::MinHeightDescriptor, &Page::MaxHeightDescriptor,
        &Page::MarginDescriptor, &Page::BackgroundDescriptor
    };

    void Page::validate_swap_chain()
    {
        if (!Content().try_as<Controls::SwapChainBackgroundPanel>()) return;
        if (visual_parent()) throw hresult_illegal_method_call(L"A page with a SwapChainBackgroundPanel must be the root.");
        for (auto key : swapChainRestrictions)
        {
            auto dp = property(*key);
            if (ReadLocalValue(dp) != unset_value() || !key->equal(GetValue(dp), initial(*key)))
                throw hresult_illegal_method_call(hstring(key->name));
        }
    }

    void Page::context_changed()
    {
        UserControl::context_changed();
        validate_swap_chain();
    }

    void Page::replacing(Property const& key, Object const& old, Object const& next)
    {
        UserControl::replacing(key, old, next);
        if ((&key == &TopAppBarDescriptor || &key == &BottomAppBarDescriptor) && next)
            validate_child(next.as<Visual>());
        if (std::find(std::begin(swapChainRestrictions), std::end(swapChainRestrictions), &key) != std::end(swapChainRestrictions)
            && Content().try_as<Controls::SwapChainBackgroundPanel>() && !key.equal(next, initial(key)))
            throw hresult_illegal_method_call(hstring(key.name));
    }

    void Page::replaced(Property const& key, Object const& old, Object const& next)
    {
        UserControl::replaced(key, old, next);
        if (&key == &TopAppBarDescriptor || &key == &BottomAppBarDescriptor)
        {
            if (old) orphan(old.as<Visual>());
            if (next) adopt(next.as<Visual>());
        }
        if (&key == &ContentDescriptor) validate_swap_chain();
    }

    Page::Visuals Page::children()
    {
        // Keep app bars in the tree for inheritance, lifetime, input and
        // painting. They are positioned independently of the content slot.
        auto result = UserControl::children();
        if (auto top = TopAppBar()) result.push_back(top);
        if (auto bottom = BottomAppBar()) result.push_back(bottom);
        return result;
    }

    static bool use_visible_bounds()
    {
        using namespace winrt::Windows::UI::ViewManagement;
        try
        {
            if (auto view = ApplicationView::GetForCurrentView())
                return view.DesiredBoundsMode() == ApplicationViewBoundsMode::UseVisible;
        }
        catch (hresult_error const&) { /* Desktop islands have no ApplicationView. */ }
        return true;
    }

    static float bar_height(Controls::AppBar const& bar)
    {
        return bar && bar.Visibility() == Xaml::Visibility::Visible ? bar.DesiredSize().Height : 0.f;
    }

    Page::Size Page::MeasureOverride(Size const& available)
    {
        auto top = TopAppBar();
        auto bottom = BottomAppBar();
        if (top) top.Measure(available);
        if (bottom) bottom.Measure(available);
        auto content = Content();
        if (!content) return {};
        auto size = available;
        if ((top || bottom) && use_visible_bounds())
            size.Height = std::max(0.f, size.Height - bar_height(top) - bar_height(bottom));
        content.Measure(size);
        return content.DesiredSize();
    }

    Page::Size Page::ArrangeOverride(Size const& size)
    {
        auto top = TopAppBar();
        auto bottom = BottomAppBar();
        auto upper = bar_height(top);
        auto lower = bar_height(bottom);
        if (top) top.Arrange({ 0, 0, size.Width, upper });
        if (bottom) bottom.Arrange({ 0, std::max(0.f, size.Height - lower), size.Width, lower });
        if (auto content = Content())
        {
            Rect slot{ 0, 0, size.Width, size.Height };
            if ((top || bottom) && use_visible_bounds())
            {
                slot.Y = upper;
                slot.Height = std::max(0.f, slot.Height - upper - lower);
            }
            content.Arrange(slot);
        }
        return size;
    }

    Page::CacheMode Page::NavigationCacheMode() { tracking.check_thread(); return cacheMode; }

    void Page::OnNavigatingFrom(Navigation::NavigatingCancelEventArgs const&) { tracking.check_thread(); }

    void Page::OnNavigatedFrom(Navigation::NavigationEventArgs const&) { tracking.check_thread(); }

    void Page::OnNavigatedTo(Navigation::NavigationEventArgs const&) { tracking.check_thread(); }
}

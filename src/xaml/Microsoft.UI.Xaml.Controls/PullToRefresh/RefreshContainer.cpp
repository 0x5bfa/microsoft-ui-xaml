// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PullToRefresh/RefreshContainer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PullToRefresh/RefreshRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Private.Controls/PullToRefresh/ScrollViewerIRefreshInfoProviderAdapter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    RefreshContainer::RefreshContainer()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::RefreshContainer>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        reset_adapter();
    }

    RefreshContainer::Visual RefreshContainer::default_content()
    {
        if (auto existing = visual.get()) return existing;
        Controls::Grid grid, hostPanel;
        grid.Name(L"Root");
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        Controls::ContentPresenter content;
        content.Name(L"ContentPresenter");
        content.Background(Media::SolidColorBrush(winrt::Windows::UI::Color{ 0, 255, 255, 255 }));
        template_binding(content, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        grid.Children().Append(content);
        hostPanel.Name(L"RefreshVisualizerPresenter");
        grid.Children().Append(hostPanel);
        return grid;
    }

    void RefreshContainer::OnApplyTemplate()
    {
        rootSize.revoke();
        if (auto old = presenter.get()) old.Children().Clear();
        auto part = GetTemplateChild(L"Root").try_as<Controls::Panel>();
        if (!part) part = visual.get().try_as<Controls::Panel>();
        templateRoot = part;
        presenter = GetTemplateChild(L"RefreshVisualizerPresenter").try_as<Controls::Panel>();
        if (part)
        {
            Media::RectangleGeometry clip;
            clip.Rect({ 0, 0, float(part.ActualWidth()), float(part.ActualHeight()) });
            part.Clip(clip);
            rootSize = part.SizeChanged(auto_revoke, [clip](Object const& sender, Xaml::SizeChangedEventArgs const& args)
            {
                auto size = args.NewSize();
                clip.Rect({ 0, 0, size.Width, size.Height });
                node(sender.as<Visual>()).sync_visual();
            });
        }

        if (!Visualizer())
        {
            Controls::RefreshVisualizer indicator;
            defaultVisualizer = indicator;
            Visualizer(indicator);
        }
        else
        {
            attach_visualizer();
            configure_direction();
        }

        if (!defaultAdapter) adapt();

        // Run after the template binding has transferred Content to the
        // presenter so a replacement ScrollViewer is already in the tree.
        auto token = RegisterPropertyChangedCallback(ContentProperty(), [weak = get_weak()](auto const&, auto const&)
        {
            if (auto control = weak.get(); control && control->defaultAdapter) control->reset_adapter();
        });
        templateTokens.emplace_back(ContentProperty(), token);
    }

    void RefreshContainer::RequestRefresh()
    {
        tracking.check_thread();
        if (auto indicator = Visualizer()) indicator.RequestRefresh();
    }

    void RefreshContainer::replaced(Property const& key, Object const& old, Object const& next)
    {
        ContentControl::replaced(key, old, next);
        if (&key == &VisualizerDescriptor)
        {
            if (next != defaultVisualizer.get()) defaultVisualizer = {};
            attach_visualizer();
            configure_direction();
        }
        else if (&key == &PullDirectionDescriptor) configure_direction();
    }

    void RefreshContainer::attach_visualizer()
    {
        requested.revoke();
        visualizerSize.revoke();
        auto indicator = Visualizer();
        if (auto hostPanel = presenter.get())
        {
            hostPanel.Children().Clear();
            // The default indicator slides outside the root on the compositor.
            // Its layout slot must not intercept presses meant for the viewer.
            node(hostPanel).update(IsHitTestVisibleDescriptor, Source::Template,
                indicator && indicator != defaultVisualizer.get() ? std::nullopt : std::optional<Object>{ box_value(false) });
            if (indicator) hostPanel.Children().Append(indicator);
        }
        if (!indicator) return;

        auto weak = get_weak();
        visualizerSize = indicator.SizeChanged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto control = weak.get(); control && control->defaultAdapter) control->reset_adapter();
        });
        requested = indicator.RefreshRequested(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto control = weak.get()) control->refresh_requested(args);
        });
    }

    void RefreshContainer::configure_direction()
    {
        auto hostPanel = presenter.get();
        if (!hostPanel) return;
        auto pull = PullDirection();
        bool vertical = pull == Direction::TopToBottom || pull == Direction::BottomToTop;
        using V = Xaml::VerticalAlignment;
        using H = Xaml::HorizontalAlignment;
        hostPanel.VerticalAlignment(!vertical ? V::Stretch : pull == Direction::TopToBottom ? V::Top : V::Bottom);
        hostPanel.HorizontalAlignment(vertical ? H::Stretch : pull == Direction::LeftToRight ? H::Left : H::Right);

        // Application visualizers retain their own size and rotation.
        if (auto indicator = defaultVisualizer.get())
        {
            indicator.as<PrivateVisualizer>().SetInternalPullDirection(pull);
            indicator.Height(vertical ? pullSize : NAN);
            indicator.Width(vertical ? NAN : pullSize);
            // A square indicator will not produce a SizeChanged notification.
            if (defaultAdapter && indicator.ActualHeight() == pullSize && indicator.ActualWidth() == pullSize)
                reset_adapter();
        }
    }

    void RefreshContainer::RefreshInfoProviderAdapter(Adapter const& value)
    {
        tracking.check_thread();
        defaultAdapter = false;
        adapter.set(value);
        adapt();
    }

    void RefreshContainer::reset_adapter()
    {
        using Default = UI::Private::Controls::implementation::ScrollViewerIRefreshInfoProviderAdapter;
        adapter.set(make<Default>(PullDirection(), nullptr).as<Adapter>());
        adapt();
    }

    void RefreshContainer::adapt()
    {
        auto part = templateRoot.get();
        auto indicator = Visualizer();
        if (!part || !indicator) return;
        auto target = indicator.as<PrivateVisualizer>();
        auto children = part.Children();
        if (children.Size())
        {
            if (auto provider = children.GetAt(0).try_as<Provider>())
            {
                target.InfoProvider(provider);
                return;
            }
        }

        if (auto currentAdapter = adapter.get())
        {
            auto provider = currentAdapter.AdaptFromTree(part, indicator.RenderSize());
            if (part != templateRoot.get() || indicator != Visualizer() || currentAdapter != adapter.get()) return;
            if (provider)
            {
                target.InfoProvider(provider);
                currentAdapter.SetAnimations(indicator);
                return;
            }
        }
        target.InfoProvider(UI::Private::Controls::implementation::find_refresh_source<Provider>(part));
    }

    void RefreshContainer::refresh_requested(Controls::RefreshRequestedEventArgs const& source)
    {
        // Each forwarded request owns its own visualizer deferral, including
        // nested requests raised by an application handler.
        RefreshRequestedEventArgs::dispatch<Controls::RefreshContainer>(*this,
            L"Microsoft.UI.Xaml.Controls.RefreshContainer.RefreshRequested",
            winrt::Windows::Foundation::Deferral([pin = get_strong(), pending = source.GetDeferral()]
            {
                pin->tracking.check_thread();
                pending.Complete();
            }));
    }

    RefreshContainer::Adapter RefreshContainer::RefreshInfoProviderAdapter() { return adapter.get(); }

    RefreshContainer::Direction RefreshContainer::DefaultPullDirection() { return Direction::TopToBottom; }
}

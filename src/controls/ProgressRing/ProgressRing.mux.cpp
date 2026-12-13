// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ProgressRing/ProgressRing.mux.h"
#include "controls/ProgressRing/RingVisual.mux.h"
#include "Controls.ProgressRingTemplateSettings.mux.g.h"
#include "controls/InfoBar/BarResources.h"
#include "runtime/ProgressRingAutomationPeer/ProgressRingAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        struct RingSource : implements<RingSource, Controls::IAnimatedVisualSource>
        {
            RingSource(bool indeterminate, UI::Composition::CompositionPropertySet const& theme)
                : m_indeterminate(indeterminate), m_theme(theme) {}

            Controls::IAnimatedVisual TryCreateAnimatedVisual(UI::Composition::Compositor const&,
                winrt::Windows::Foundation::IInspectable& diagnostics)
            {
                diagnostics = nullptr;
                return m_indeterminate ? mux::progress::indeterminate(m_theme) : mux::progress::determinate(m_theme);
            }
        private:
            bool m_indeterminate;
            UI::Composition::CompositionPropertySet m_theme;
        };
    }

    ProgressRing::ProgressRing()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::ProgressRing>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, make<ProgressRingTemplateSettings>());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(IsHitTestVisibleDescriptor, box_value(false));
        initialize(MinWidthDescriptor, box_value(16.));
        initialize(MinHeightDescriptor, box_value(16.));
        initialize(WidthDescriptor, box_value(32.));
        initialize(HeightDescriptor, box_value(32.));
        initialize(HorizontalAlignmentDescriptor, box_value(Xaml::HorizontalAlignment::Center));
        initialize(VerticalAlignmentDescriptor, box_value(Xaml::VerticalAlignment::Center));
        SizeChanged([weak = get_weak()](auto const&, Xaml::SizeChangedEventArgs const& args)
        {
            if (auto ring = weak.get()) ring->UpdateTemplateSettings(args.NewSize().Width);
        });
    }

    ProgressRing::Peer ProgressRing::OnCreateAutomationPeer()
    {
        return Automation::Peers::ProgressRingAutomationPeer(self().as<Controls::ProgressRing>());
    }

    ProgressRing::Visual ProgressRing::default_content()
    {
        Controls::Grid grid;
        grid.Name(L"LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
#if __has_include("controls/AnimatedVisualPlayer/AnimatedVisualPlayer.mux.h")
        Controls::AnimatedVisualPlayer player;
        player.Name(L"LottiePlayer");
        player.AutoPlay(false);
        player.Stretch(Media::Stretch::Fill);
        grid.Children().Append(player);
#endif
        return grid;
    }

    void ProgressRing::OnApplyTemplate()
    {
        m_player.set(GetTemplateChild(L"LottiePlayer").try_as<Controls::IAnimatedVisualPlayer>());
        UpdateTemplateSettings(ActualWidth());
        UpdateStates();
    }

    void ProgressRing::loaded(bool live, bool deferred)
    {
        Control::loaded(live, deferred);
        if (live) UpdateStates();
        else Stop();
    }

    void ProgressRing::UpdateTemplateSettings(double width)
    {
        auto settings = get_self<ProgressRingTemplateSettings>(TemplateSettings());
        double diameter = width * .1 + (width > 0. && width <= 40. ? 1. : 0.);
        settings->update(settings->EllipseDiameterDescriptor, Source::Inherited, box_value(diameter));
        settings->update(settings->EllipseOffsetDescriptor, Source::Inherited,
            box_value(Xaml::Thickness{ 0, width * .5 - diameter, 0, 0 }));
        settings->update(settings->MaxSideLengthDescriptor, Source::Inherited, box_value(width));
    }

    void ProgressRing::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            ReleaseVisual();
            m_player.set(nullptr);
        }
        Control::replaced(key, old, next);
        if (&key == &ForegroundDescriptor || &key == &BackgroundDescriptor) UpdateColors();
        else if (&key == &IsIndeterminateDescriptor || &key == &IsActiveDescriptor
#ifdef MUX_PRERELEASE
            || &key == &DeterminateSourceDescriptor || &key == &IndeterminateSourceDescriptor
#endif
            ) UpdateStates();
        else if (!m_updatingRange && (&key == &MinimumDescriptor || &key == &MaximumDescriptor || &key == &ValueDescriptor))
        {
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ m_updatingRange };
            m_updatingRange = true;
            if (&key == &MinimumDescriptor && Maximum() < Minimum()) Maximum(Minimum());
            if (&key == &MaximumDescriptor && Minimum() > Maximum()) Minimum(Maximum());
            if (Value() > Maximum()) Value(Maximum());
            else if (Value() < Minimum()) Value(Minimum());
            if (IsActive() && !IsIndeterminate()) UpdateProgress();
        }
    }

    void ProgressRing::UpdateStates()
    {
        auto active = IsActive();
        go_to_state(!active ? L"Inactive" : IsIndeterminate() ? L"Active" : L"DeterminateActive", true);
        using View = Automation::Peers::AccessibilityView;
        Automation::AutomationProperties::SetAccessibilityView(self(), active ? View::Content : View::Raw);
        if (!applied) return;
        if (active)
        {
            UpdateSource();
            UpdateProgress();
        }
        else Stop();
    }

    void ProgressRing::UpdateSource()
    {
        Controls::IAnimatedVisualSource custom{ nullptr };
        bool indeterminate = IsIndeterminate();
#ifdef MUX_PRERELEASE
        custom = indeterminate ? IndeterminateSource() : DeterminateSource();
#endif
        auto current = m_source.get();
        if (current && indeterminate == m_indeterminate && (custom ? current == custom : !!m_theme)) return;
        ReleaseVisual();
        m_indeterminate = indeterminate;
        auto compositor = GetVisualInternal().Compositor();
        if (!custom)
        {
            m_theme = compositor.CreatePropertySet();
            UpdateColors();
            custom = make<RingSource>(indeterminate, m_theme);
        }
        m_source.set(custom);
        if (auto player = m_player.get()) player.Source(custom);
        else if (!Template())
        {
            Object diagnostics{ nullptr };
            auto animation = custom.TryCreateAnimatedVisual(compositor, diagnostics);
            if (animation && animation.RootVisual()) m_visual.set(animation);
        }
    }

    void ProgressRing::UpdateColors()
    {
        if (!m_theme) return;
        using Color = winrt::Windows::UI::Color;
        auto set = [&](hstring const& part, Media::Brush const& brush, hstring const& key, Color color)
        {
            auto solid = brush.try_as<Media::SolidColorBrush>();
            if (!solid)
                if (auto fallback = resource(key)) solid = fallback->try_as<Media::SolidColorBrush>();
            if (solid) color = solid.Color();
            m_theme.InsertVector4(part, { float(color.R), float(color.G), float(color.B), float(color.A) });
        };
        set(L"Foreground", Foreground(), L"SystemControlHighlightAccentBrush", { 255, 0, 120, 215 });
        set(L"Background", Background(), L"SystemControlBackgroundBaseLowBrush", {});
    }

    void ProgressRing::Stop()
    {
        if (auto player = m_player.get()) player.Stop();
        if (auto animation = m_visual.get()) animation.RootVisual().Properties().StopAnimation(L"Progress");
    }

    void ProgressRing::ReleaseVisual()
    {
        Stop();
        if (auto animation = m_visual.get())
        {
            auto view = animation.RootVisual();
            if (auto parent = view.Parent()) parent.Children().Remove(view);
            animation.Close();
            m_visual.set(nullptr);
        }
        m_source.set(nullptr);
        m_theme = nullptr;
    }

    void ProgressRing::UpdateProgress()
    {
        auto min = Minimum(), range = Maximum() - min;
        auto progress = [&](double value)
        {
            return range > 0 && std::isfinite(value) ? std::clamp((value - min) / range, 0., 1.) : 0.;
        };
        auto loop = IsIndeterminate();
        double from = loop ? 0. : progress(m_oldValue);
        double to = loop ? 1. : progress(Value());
        if (auto player = m_player.get())
        {
            if (from < to) (void)player.PlayAsync(from, to, loop);
            else player.SetProgress(to);
        }
        else if (auto animation = m_visual.get())
        {
            auto properties = animation.RootVisual().Properties();
            properties.StopAnimation(L"Progress");
            properties.InsertScalar(L"Progress", float(to));
            auto duration = std::chrono::duration_cast<winrt::Windows::Foundation::TimeSpan>(animation.Duration() * (to - from));
            if (duration >= std::chrono::milliseconds(1))
            {
                auto compositor = properties.Compositor();
                auto curve = compositor.CreateScalarKeyFrameAnimation();
                curve.Duration(duration);
                curve.InsertKeyFrame(0, float(from));
                curve.InsertKeyFrame(1, float(to), compositor.CreateLinearEasingFunction());
                if (loop) curve.IterationBehavior(UI::Composition::AnimationIterationBehavior::Forever);
                properties.StartAnimation(L"Progress", curve);
            }
        }
        else return;
        if (!loop) m_oldValue = Value();
    }

    void ProgressRing::paint(Surface& surface, Rect const& bounds, double)
    {
        // SolidColorBrush changes also invalidate the owner through UIElement's subscriptions.
        UpdateColors();
        if (!surface.container || !IsActive()) return;
        if (auto animation = m_visual.get())
        {
            auto size = animation.Size();
            if (size.x <= 0 || size.y <= 0) return;
            auto view = animation.RootVisual();
            view.Scale({ bounds.Width / size.x, bounds.Height / size.y, 1 });
            if (auto old = view.Parent()) old.Children().Remove(view);
            surface.container.Children().InsertAtTop(view);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring ProgressRingAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto ring = Owner().try_as<Controls::ProgressRing>(); ring && ring.IsActive() && ring.IsIndeterminate())
            return Controls::implementation::bar_resource(L"ProgressRingIndeterminateStatus", L"Busy") + L" " + name;
        return name;
    }

    hstring ProgressRingAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"ProgressRingName", L"ProgressRing");
    }
}

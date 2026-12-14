// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressRing/ProgressRing.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressRing/RingVisual.mux.h"
#include "Controls.ProgressRingTemplateSettings.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ProgressRingAutomationPeer/ProgressRingAutomationPeer.mux.h"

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
        UpdateDefaultBrushes();
        Controls::Grid grid;
        grid.Name(L"LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        Controls::AnimatedVisualPlayer player;
        player.Name(L"LottiePlayer");
        player.AutoPlay(false);
        player.Stretch(Media::Stretch::Fill);
        grid.Children().Append(player);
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
        else if (auto player = m_player.get()) player.Stop();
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
            if (auto player = m_player.get()) player.Stop();
            m_theme = nullptr;
            m_source.set(nullptr);
            m_player.set(nullptr);
        }
        Control::replaced(key, old, next);
        if (&key == &ActualThemeDescriptor && applied && !Template()) UpdateDefaultBrushes();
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
        auto player = m_player.get();
        if (!applied || !player) return;
        if (!Template())
        {
            if (auto root = visual.get()) root.Opacity(active ? 1. : 0.);
            Automation::AutomationProperties::SetAccessibilityView(player.as<Visual>(), active ? View::Content : View::Raw);
        }
        if (active)
        {
            UpdateSource();
            UpdateProgress();
        }
        else player.Stop();
    }

    void ProgressRing::UpdateSource()
    {
        Controls::IAnimatedVisualSource custom{ nullptr };
        bool indeterminate = IsIndeterminate();
#ifdef MUX_PRERELEASE
        custom = indeterminate ? IndeterminateSource() : DeterminateSource();
#endif
        auto player = m_player.get();
        auto current = m_source.get();
        if (current && current == player.Source() && indeterminate == m_indeterminate &&
            (custom ? current == custom : !!m_theme)) return;
        m_indeterminate = indeterminate;
        m_theme = nullptr;
        if (!custom)
        {
            m_theme = player.ProgressObject().Compositor().CreatePropertySet();
            UpdateColors();
            custom = make<RingSource>(indeterminate, m_theme);
        }
        m_source.set(custom);
        player.Source(custom);
    }

    void ProgressRing::UpdateDefaultBrushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"ProgressRingForegroundThemeBrush", { 255, 0, 103, 192 }, { 255, 96, 205, 255 });
        brushes.set(BackgroundDescriptor, L"ProgressRingBackgroundThemeBrush", {}, {});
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
        auto player = m_player.get();
        if (!player) return;
        if (loop) m_started = std::chrono::steady_clock::now();
        if (from < to) (void)player.PlayAsync(from, to, loop);
        else player.SetProgress(to);
        if (!loop) m_oldValue = Value();
    }

    void ProgressRing::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        // The player owns the composition visual. RenderTargetBitmap uses an
        // offscreen surface with no container, so draw the corresponding frame.
        UpdateColors();
        if (surface.container || !m_theme || Template() || !IsActive()) return;
        auto loop = IsIndeterminate();
        auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_started).count();
        double phase = std::fmod(elapsed / 2., 1.);
        double start = loop ? 2.5 * phase + std::max(0., phase - .5) : 0.;
        double sweep = loop ? std::max(.0001, std::min(phase, 1. - phase)) :
            Maximum() > Minimum() && std::isfinite(Value()) ?
                std::clamp((Value() - Minimum()) / (Maximum() - Minimum()), 0., 1.) : 0.;

        // Geometry, transforms and rounded caps from the two Lottie visuals.
        float scale = loop ? 5.f / 80 : 1.77f / 32;
        auto arc = [&](Media::Brush const& brush, double offset, double length)
        {
            if (!brush || length <= 0.) return;
            Surface::Fill fill{ bounds };
            fill.draw = [=](ID2D1RenderTarget* target, ID2D1Brush* ink)
            {
                float side = std::min(bounds.Width, bounds.Height);
                float stroke = side * 1.5f * scale;
                float radius = (loop ? 7.f : 8.f) * scale;
                auto size = D2D1::SizeF(bounds.Width * radius, bounds.Height * radius);
                auto center = D2D1::Point2F(bounds.X + bounds.Width / 2, bounds.Y + bounds.Height / 2);
                if (length >= 1.)
                {
                    target->DrawEllipse(D2D1::Ellipse(center, size.width, size.height), ink, stroke);
                    return;
                }
                auto point = [&](double turn)
                {
                    double angle = turn * 6.283185307179586;
                    return D2D1::Point2F(center.x + size.width * float(std::sin(angle)),
                        center.y - size.height * float(std::cos(angle)));
                };
                com_ptr<ID2D1Factory> factory;
                target->GetFactory(factory.put());
                com_ptr<ID2D1PathGeometry> geometry;
                check_hresult(factory->CreatePathGeometry(geometry.put()));
                com_ptr<ID2D1GeometrySink> sink;
                check_hresult(geometry->Open(sink.put()));
                sink->BeginFigure(point(offset), D2D1_FIGURE_BEGIN_HOLLOW);
                sink->AddArc(D2D1::ArcSegment(point(offset + length), size, 0, D2D1_SWEEP_DIRECTION_CLOCKWISE,
                    length > .5 ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
                sink->EndFigure(D2D1_FIGURE_END_OPEN);
                check_hresult(sink->Close());
                auto caps = D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND);
                com_ptr<ID2D1StrokeStyle> style;
                check_hresult(factory->CreateStrokeStyle(&caps, nullptr, 0, style.put()));
                target->DrawGeometry(geometry.get(), ink, stroke, style.get());
            };
            surface.shape(std::move(fill), brush, opacity);
        };
        arc(Background(), 0., 1.);
        arc(Foreground(), start, sweep);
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

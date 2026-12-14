// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBar.mux.h"
#include "Controls.ProgressBarTemplateSettings.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ProgressBarAutomationPeer/ProgressBarAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void ProgressBar::UpdateDefaultBrushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"ProgressBarForeground", { 255, 0, 103, 192 }, { 255, 96, 205, 255 });
        brushes.set(BackgroundDescriptor, L"ProgressBarBackground", { 114, 0, 0, 0 }, { 139, 255, 255, 255 });
    }

    ProgressBar::ProgressBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::ProgressBar>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, make<ProgressBarTemplateSettings>());
        initialize(MaximumDescriptor, box_value(100.));
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(MinHeightDescriptor, box_value(3.));
        initialize(VerticalAlignmentDescriptor, box_value(Xaml::VerticalAlignment::Center));
    }

    ProgressBar::Peer ProgressBar::OnCreateAutomationPeer()
    {
        return Automation::Peers::ProgressBarAutomationPeer(self().as<Controls::ProgressBar>());
    }

    ProgressBar::Visual ProgressBar::default_content()
    {
        UpdateDefaultBrushes();
        Controls::Grid grid;
        grid.Name(L"LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        Controls::Border border;
        border.Name(L"ProgressBarRoot");
        template_binding(border, Controls::Border::PaddingProperty(), PaddingProperty());
        template_binding(border, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(border, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(border, Controls::Border::CornerRadiusProperty(), CornerRadiusProperty());
        Controls::Grid indicators;
        template_binding(indicators, HeightProperty(), MinHeightProperty());
        border.Child(indicators);
        grid.Children().Append(border);
        Shapes::Rectangle track;
        track.Name(L"ProgressBarTrack");
        track.RadiusX(.5);
        track.RadiusY(.5);
        track.Height(1);
        track.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(track, Shapes::Shape::FillProperty(), BackgroundProperty());
        indicators.Children().Append(track);
        for (auto name : { L"DeterminateProgressBarIndicator", L"IndeterminateProgressBarIndicator",
            L"IndeterminateProgressBarIndicator2" })
        {
            Shapes::Rectangle indicator;
            indicator.Name(name);
            indicator.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
            indicator.RadiusX(1.5);
            indicator.RadiusY(1.5);
            indicator.RenderTransform(Media::CompositeTransform{});
            indicators.Children().Append(indicator);
        }
        return grid;
    }

    void ProgressBar::OnApplyTemplate()
    {
        if (auto grid = GetTemplateChild(L"LayoutRoot").try_as<Controls::Grid>())
            m_rootSizeChanged = grid.SizeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto bar = weak.get())
                {
                    bar->UpdateTemplateSettings();
                    bar->UpdateIndicator();
                }
            });
        UpdateTemplateSettings();
        UpdateIndicator();
    }

    void ProgressBar::loaded(bool live, bool deferred)
    {
        RangeBase::loaded(live, deferred);
        if (live) UpdateStates();
        else AnimateIndicators(false);
    }

    void ProgressBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            m_rootSizeChanged.revoke();
            AnimateIndicators(false);
        }
        RangeBase::replaced(key, old, next);
        if (&key == &ActualThemeDescriptor && applied && !Template()) UpdateDefaultBrushes();
        if (&key == &ValueDescriptor || &key == &MinimumDescriptor || &key == &MaximumDescriptor)
        {
            if (auto current = peer.get(); current && Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
            {
                using Ids = Automation::RangeValuePatternIdentifiers;
                auto property = &key == &MinimumDescriptor ? Ids::MinimumProperty() :
                    &key == &MaximumDescriptor ? Ids::MaximumProperty() : Ids::ValueProperty();
                current.RaisePropertyChangedEvent(property, old, next);
            }
            UpdateIndicator();
        }
        else if (&key == &PaddingDescriptor || &key == &BorderThicknessDescriptor)
        {
            UpdateTemplateSettings();
            UpdateIndicator();
        }
        else if (&key == &IsIndeterminateDescriptor || &key == &ShowPausedDescriptor || &key == &ShowErrorDescriptor)
            UpdateIndicator();
        else if (&key == &VisibilityDescriptor || &key == &ForegroundDescriptor) UpdateStates();
    }

    void ProgressBar::UpdateIndicator()
    {
        auto grid = GetTemplateChild(L"LayoutRoot").try_as<Controls::Grid>();
        auto indicator = GetTemplateChild(L"DeterminateProgressBarIndicator").try_as<Shapes::Rectangle>();
        if (grid && indicator)
        {
            auto padding = Padding();
            auto border = BorderThickness();
            auto xamlRoot = grid.XamlRoot();
            auto scale = xamlRoot ? xamlRoot.RasterizationScale() : 1.;
            auto roundSide = [&](double value)
            {
                return grid.UseLayoutRounding() && scale > 0 ? std::round(value * scale) / scale : value;
            };
            auto width = std::max(0., grid.ActualWidth() - padding.Left - padding.Right -
                roundSide(border.Left) - roundSide(border.Right));

            // Re-entering the previous state triggers RepositionThemeAnimation.
            go_to_state(ShowError() ? L"UpdatingError" : L"Updating", true);
            if (IsIndeterminate())
            {
                indicator.Width(0);
                if (auto first = GetTemplateChild(L"IndeterminateProgressBarIndicator").try_as<Shapes::Rectangle>())
                    first.Width(width * .4);
                if (auto second = GetTemplateChild(L"IndeterminateProgressBarIndicator2").try_as<Shapes::Rectangle>())
                    second.Width((ShowPaused() || ShowError()) ? width : width * .6);
            }
            else
            {
                auto range = Maximum() - Minimum();
                auto length = range > DBL_EPSILON ? width * std::clamp((Value() - Minimum()) / range, 0., 1.) : 0.;
                auto settings = get_self<ProgressBarTemplateSettings>(TemplateSettings());
                settings->update(settings->IndicatorLengthDeltaDescriptor, Source::Inherited,
                    box_value(indicator.ActualWidth() - length));
                indicator.Width(length);
            }
        }
        UpdateStates();
    }

    void ProgressBar::UpdateTemplateSettings()
    {
        auto grid = GetTemplateChild(L"LayoutRoot").try_as<Controls::Grid>();
        if (!grid) return;
        auto width = grid.ActualWidth(), height = grid.ActualHeight();
        auto settings = get_self<ProgressBarTemplateSettings>(TemplateSettings());
        auto set = [&](Property const& key, double value) { settings->update(key, Source::Inherited, box_value(value)); };
        set(settings->ContainerAnimationStartPositionDescriptor, width * -.4);
        set(settings->ContainerAnimationEndPositionDescriptor, width * .4 * 3.);
        set(settings->Container2AnimationStartPositionDescriptor, width * .6 * -1.5);
        set(settings->Container2AnimationEndPositionDescriptor, width * .6 * 1.66);
        set(settings->ContainerAnimationMidPositionDescriptor, 0.);
        set(settings->EllipseAnimationEndPositionDescriptor, width / 3.);
        set(settings->EllipseAnimationWellPositionDescriptor, width * 2. / 3.);
        set(settings->EllipseDiameterDescriptor, width <= 180. ? 4. : width <= 280. ? 5. : 6.);
        set(settings->EllipseOffsetDescriptor, width <= 180. ? 4. : width <= 280. ? 7. : 9.);
        auto padding = Padding();
        Media::RectangleGeometry clip;
        clip.Rect({ float(padding.Left), float(padding.Top), float(std::max(0., width - padding.Left - padding.Right)),
            float(std::max(0., height - padding.Top - padding.Bottom)) });
        settings->update(settings->ClipRectDescriptor, Source::Inherited, clip);
        if (!Template()) grid.Clip(clip);
    }

    void ProgressBar::UpdateStates()
    {
        bool busy = IsIndeterminate() && Visibility() == Xaml::Visibility::Visible;
        bool paused = ShowPaused(), error = ShowError();
        go_to_state(busy ? (error ? L"IndeterminateError" : paused ? L"IndeterminatePaused" : L"Indeterminate") :
            (error ? L"Error" : paused ? L"Paused" : L"Determinate"), true);
        if (!applied || Template() || !visual.get()) return;
        Media::Brush fill = Foreground();
        if (error || paused)
        {
            auto color = resource(error ? L"ProgressBarErrorForegroundColor" : L"ProgressBarPausedForegroundColor");
            fill = Media::SolidColorBrush(color ? unbox_value<winrt::Windows::UI::Color>(*color) :
                error ? winrt::Windows::UI::Color{ 255, 196, 43, 28 } : winrt::Windows::UI::Color{ 255, 157, 93, 0 });
        }
        auto part = [&](hstring const& name, bool show)
        {
            auto bar = GetTemplateChild(name).as<Shapes::Rectangle>();
            bar.Fill(fill);
            bar.Opacity(show ? 1. : 0.);
        };
        part(L"DeterminateProgressBarIndicator", !busy);
        part(L"IndeterminateProgressBarIndicator", busy && !paused && !error);
        part(L"IndeterminateProgressBarIndicator2", busy);
        AnimateIndicators(busy && !paused && !error && !!XamlRoot());
    }

    void ProgressBar::AnimateIndicators(bool play)
    {
        if (auto running = m_animation.get())
        {
            running.Stop();
            m_animation.set(nullptr);
        }
        if (!play) return;
        using namespace Media::Animation;
        using namespace std::chrono_literals;
        auto settings = TemplateSettings();
        Storyboard storyboard;
        storyboard.RepeatBehavior({ 0., {}, RepeatBehaviorType::Forever });
        auto animate = [&](hstring const& name, double from, double to, bool second)
        {
            DoubleAnimationUsingKeyFrames animation;
            auto discrete = [&](winrt::Windows::Foundation::TimeSpan time, double value)
            {
                DiscreteDoubleKeyFrame frame;
                frame.KeyTime({ time });
                frame.Value(value);
                animation.KeyFrames().Append(frame);
            };
            discrete(0ms, from);
            if (second) discrete(750ms, from);
            SplineDoubleKeyFrame frame;
            frame.KeyTime({ second ? 2000ms : 1500ms });
            frame.Value(to);
            KeySpline spline;
            spline.ControlPoint1({ .4f, 0 });
            spline.ControlPoint2({ .6f, 1 });
            frame.KeySpline(spline);
            animation.KeyFrames().Append(frame);
            if (!second) discrete(2000ms, to);
            Storyboard::SetTarget(animation, GetTemplateChild(name).as<Element>().RenderTransform());
            Storyboard::SetTargetProperty(animation, L"TranslateX");
            storyboard.Children().Append(animation);
        };
        animate(L"IndeterminateProgressBarIndicator", settings.ContainerAnimationStartPosition(), settings.ContainerAnimationEndPosition(), false);
        animate(L"IndeterminateProgressBarIndicator2", settings.Container2AnimationStartPosition(), settings.Container2AnimationEndPosition(), true);
        m_animation.set(storyboard);
        storyboard.Begin();
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring ProgressBarAutomationPeer::GetNameCore()
    {
        auto name = RangeBaseAutomationPeer::GetNameCore();
        if (auto bar = Owner().try_as<Controls::ProgressBar>())
        {
            using Controls::implementation::bar_resource;
            if (bar.ShowError()) return bar_resource(L"ProgressBarErrorStatus", L"Error") + name;
            if (bar.ShowPaused()) return bar_resource(L"ProgressBarPausedStatus", L"Paused") + name;
            if (bar.IsIndeterminate()) return bar_resource(L"ProgressBarIndeterminateStatus", L"Busy") + name;
        }
        return name;
    }
}

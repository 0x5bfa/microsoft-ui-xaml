// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PullToRefresh/RefreshVisualizer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PullToRefresh/RefreshRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PullToRefresh/RefreshStateChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include <numbers>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        Controls::SymbolIcon refresh_icon()
        {
            Controls::SymbolIcon icon(Controls::Symbol::Refresh);
            icon.Height(30);
            icon.Width(30);
            return icon;
        }
    }

    RefreshVisualizer::RefreshVisualizer()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::RefreshVisualizer>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(HeightDescriptor, box_value(100.0));
    }

    RefreshVisualizer::Visual RefreshVisualizer::default_content()
    {
        Controls::Grid grid;
        grid.Name(L"Root");
        grid.MinHeight(80);
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        return grid;
    }

    void RefreshVisualizer::OnApplyTemplate()
    {
        detach_content();
        auto target = GetTemplateChild(L"Root").try_as<Controls::Panel>();
        if (!target) target = visual.get().try_as<Controls::Panel>();
        panel = target;
        if (!Content()) Content(refresh_icon());
        else present_content();
    }

    void RefreshVisualizer::detach_content()
    {
        sizeChanged.revoke();
        if (auto child = indicator.get())
        {
            auto target = Hosting::ElementCompositionPreview::GetElementVisual(child);
            for (auto name : { L"Opacity", L"RotationAngle", L"Scale.XY", L"Translation.X", L"Translation.Y" })
                target.StopAnimation(name);
            target.Properties().InsertVector3(L"Translation", {});
            node(child).update(OpacityDescriptor, Source::Animation, std::nullopt);
        }
        indicator = {};
        if (auto old = panel.get()) old.Children().Clear();
    }

    void RefreshVisualizer::present_content()
    {
        detach_content();
        auto target = panel.get();
        if (!target) return;
        auto child = Content();
        if (!child) child = refresh_icon();
        indicator = child;
        auto container = child.try_as<Element>();
        if (!container)
        {
            Controls::Grid wrapper;
            wrapper.Children().Append(child);
            container = wrapper;
        }
        container.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        container.VerticalAlignment(Xaml::VerticalAlignment::Center);
        target.Children().Append(container);
        Hosting::ElementCompositionPreview::SetIsTranslationEnabled(child, true);
        sizeChanged = container.SizeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto control = weak.get()) control->update_content();
        });
        update_content();
    }

    void RefreshVisualizer::RequestRefresh()
    {
        tracking.check_thread();
        auto pin = get_strong();
        set_state(Status::Refreshing);
        if (auto provider = InfoProvider()) provider.OnRefreshStarted();
        RefreshRequestedEventArgs::dispatch<Controls::RefreshVisualizer>(*this,
            L"Microsoft.UI.Xaml.Controls.RefreshVisualizer.RefreshRequested",
            winrt::Windows::Foundation::Deferral([pin]
            {
                pin->tracking.check_thread();
                pin->set_state(Status::Idle);
                if (auto provider = pin->InfoProvider()) provider.OnRefreshCompleted();
            }));
    }

    void RefreshVisualizer::set_state(Status value)
    {
        if (value != State()) update(StateDescriptor, Source::Local, box_value(value));
    }

    void RefreshVisualizer::SetInternalPullDirection(Direction const& value)
    {
        tracking.check_thread();
        direction = value;
        update_content();
    }

    void RefreshVisualizer::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &InfoProviderDescriptor) provider_changed(next.try_as<Provider>());
        else if (&key == &OrientationDescriptor) update_content();
        else if (&key == &ContentDescriptor) present_content();
        else if (&key == &StateDescriptor)
        {
            update_content();
            using Changed = winrt::Windows::Foundation::TypedEventHandler<Controls::RefreshVisualizer, Controls::RefreshStateChangedEventArgs>;
            raise<Changed>(L"Microsoft.UI.Xaml.Controls.RefreshVisualizer.RefreshStateChanged",
                self().as<Controls::RefreshVisualizer>(), make<RefreshStateChangedEventArgs>(unbox_value<Status>(old), unbox_value<Status>(next)));
        }
    }

    void RefreshVisualizer::provider_changed(Provider const& provider)
    {
        interactingChanged.revoke();
        ratioChanged.revoke();
        interactionRatio = 0;
        interacting = false;
        executionRatio = provider ? provider.ExecutionRatio() : 1.0;
        if (provider)
        {
            auto weak = get_weak();
            interactingChanged = provider.IsInteractingForRefreshChanged(auto_revoke, [weak](Provider const& sender, auto const&)
            {
                if (auto control = weak.get(); control && control->InfoProvider() == sender)
                    control->interaction_changed(sender.IsInteractingForRefresh());
            });
            ratioChanged = provider.InteractionRatioChanged(auto_revoke, [weak](Provider const& sender, auto const& args)
            {
                if (auto control = weak.get(); control && control->InfoProvider() == sender)
                    control->ratio_changed(args.InteractionRatio());
            });
        }
    }

    void RefreshVisualizer::interaction_changed(bool value)
    {
        interacting = value;
        if (interacting) return;
        if (State() == Status::Pending) RequestRefresh();
        else if (State() != Status::Refreshing) set_state(Status::Idle);
    }

    void RefreshVisualizer::ratio_changed(double ratio)
    {
        const bool wasAtZero = interactionRatio == 0;
        interactionRatio = ratio;
        if (!interacting)
        {
            if (State() != Status::Refreshing) set_state(ratio > 0 ? Status::Peeking : Status::Idle);
            return;
        }
        switch (State())
        {
        case Status::Idle:
            if (wasAtZero && ratio > executionRatio) set_state(Status::Pending);
            else if (ratio > 0) set_state(wasAtZero ? Status::Interacting : Status::Peeking);
            break;
        case Status::Interacting:
            if (ratio <= 0) set_state(Status::Idle);
            else if (ratio > executionRatio) set_state(Status::Pending);
            break;
        case Status::Pending:
            if (ratio <= executionRatio) set_state(Status::Interacting);
            else if (ratio <= 0) set_state(Status::Idle);
            break;
        default:
            break;
        }
    }

    float RefreshVisualizer::starting_angle()
    {
        using Mode = Controls::RefreshVisualizerOrientation;
        auto orientation = Orientation();
        if (orientation == Mode::Rotate270DegreesCounterclockwise ||
            (orientation == Mode::Auto && direction == Direction::LeftToRight)) return -90.f;
        if (orientation == Mode::Rotate90DegreesCounterclockwise ||
            (orientation == Mode::Auto && direction == Direction::RightToLeft)) return 90.f;
        return 0;
    }

    void RefreshVisualizer::update_content()
    {
        auto child = indicator.get();
        if (!child) return;
        auto target = Hosting::ElementCompositionPreview::GetElementVisual(child);
        auto size = child.RenderSize();
        child.CenterPoint({ size.Height / 2, size.Width / 2, 0 });
        auto compositor = target.Compositor();
        auto state = State();
        float degrees = starting_angle();
        float radians = degrees * std::numbers::pi_v<float> / 180.f;
        bool vertical = direction == Direction::TopToBottom || direction == Direction::BottomToTop;
        bool reverse = direction == Direction::BottomToTop || direction == Direction::RightToLeft;
        auto rootPanel = panel.get();
        float dimension = rootPanel ? float(vertical ? rootPanel.ActualHeight() : rootPanel.ActualWidth()) : 0.f;
        if (reverse) dimension = -dimension;

        target.StopAnimation(L"Opacity");
        target.StopAnimation(L"RotationAngle");
        target.StopAnimation(L"Translation.X");
        target.StopAnimation(L"Translation.Y");
        child.Rotation(degrees);
        float opacity = state == Status::Idle || state == Status::Interacting ? .4f : 1.f;
        target.RotationAngle(radians);
        node(child).update(OpacityDescriptor, Source::Animation, box_value(double(opacity)));
        if (state == Status::Idle)
        {
            target.Properties().InsertVector3(L"Translation", {});
        }
        else if (state == Status::Interacting)
        {
            auto provider = InfoProvider();
            if (!provider) return;
            auto properties = provider.CompositionProperties();
            if (!properties) return;
            auto ratio = hstring(L"data.") + provider.InteractionRatioCompositionProperty();
            auto start = [&](hstring const& name, hstring const& expression)
            {
                auto animation = compositor.CreateExpressionAnimation(expression);
                animation.SetReferenceParameter(L"data", properties);
                animation.SetScalarParameter(L"angle", radians);
                animation.SetScalarParameter(L"thresholdRatio", float(executionRatio));
                animation.SetScalarParameter(L"rootSize", dimension);
                target.StartAnimation(name, animation);
            };
            start(L"RotationAngle", L"angle + Pi * (Clamp(" + ratio + L", 0, thresholdRatio) / thresholdRatio) * 2");
            start(L"Opacity", L"0.6 * " + ratio + L" + 0.4");
            start(vertical ? L"Translation.Y" : L"Translation.X",
                L"(1 - thresholdRatio) * rootSize * 0.5 * Min(" + ratio + L" / thresholdRatio, 1)");
        }
        else if (state == Status::Pending)
        {
            auto scale = compositor.CreateVector2KeyFrameAnimation();
            scale.InsertKeyFrame(.5f, { 1.5f, 1.5f });
            scale.InsertKeyFrame(1.f, { 1.f, 1.f });
            scale.Duration(std::chrono::milliseconds(300));
            target.StartAnimation(L"Scale.XY", scale);
        }
        else if (state == Status::Refreshing)
        {
            auto spin = compositor.CreateScalarKeyFrameAnimation();
            auto easing = compositor.CreateLinearEasingFunction();
            spin.InsertKeyFrame(0, radians, easing);
            spin.InsertKeyFrame(1, radians + 2 * std::numbers::pi_v<float>, easing);
            spin.Duration(std::chrono::milliseconds(500));
            spin.IterationBehavior(UI::Composition::AnimationIterationBehavior::Forever);
            target.StartAnimation(L"RotationAngle", spin);
            auto provider = InfoProvider();
            float distance = dimension * (provider ? (1.f - float(provider.ExecutionRatio())) * .5f : 1.f);
            target.Properties().InsertVector3(L"Translation", { vertical ? 0.f : distance, vertical ? distance : 0.f, 0 });
        }
    }

    RefreshVisualizer::Provider RefreshVisualizer::InfoProvider() { return GetValue(InfoProviderProperty()).try_as<Provider>(); }

    void RefreshVisualizer::InfoProvider(Provider const& value) { update(InfoProviderDescriptor, Source::Local, value); }
}

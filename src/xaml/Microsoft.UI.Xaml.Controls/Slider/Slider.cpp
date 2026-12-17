// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_SLIDERTEMPLATE)
    Slider::Visual Slider::default_content()
    {
        using Color = winrt::Windows::UI::Color;
        Controls::Grid panel;
        get_self<Xaml::implementation::FrameworkElement>(panel.as<Element>())->scopeRoot = true;
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            panel.RowDefinitions().Append(row);
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            panel.ColumnDefinitions().Append(column);
        }
        Controls::ContentPresenter header;
        header.Name(L"HeaderContentPresenter");
        template_binding(header, Controls::ContentPresenter::ContentTemplateProperty(), HeaderTemplateProperty());
        template_binding(header, Controls::ContentPresenter::ContentProperty(), HeaderProperty());
        panel.Children().Append(header);

        Controls::Grid container;
        container.Name(L"SliderContainer");
        Controls::Grid::SetColumn(container, 1);
        Controls::Grid::SetRow(container, 1);
        panel.Children().Append(container);

        for (bool vert : { false, true })
        {
            Controls::Grid grid;
            grid.Name(vert ? L"VerticalTemplate" : L"HorizontalTemplate");
            grid.MinWidth(vert ? 44 : 24);
            grid.MinHeight(vert ? 24 : 44);
            container.Children().Append(grid);
            for (bool decrease : { false, true })
            {
                Shapes::Rectangle rect;
                rect.Name(vert ? (decrease ? L"VerticalDecreaseRect" : L"VerticalTrackRect") :
                    (decrease ? L"HorizontalDecreaseRect" : L"HorizontalTrackRect"));
                if (vert) rect.Width(4);
                else rect.Height(4);
                if (decrease ? !!Foreground() : !!Background())
                    template_binding(rect, Shapes::Shape::FillProperty(), decrease ? ForegroundProperty() : BackgroundProperty());
                else rect.Fill(Media::SolidColorBrush(decrease ? Color{ 255, 0, 103, 192 } : Color{ 130, 109, 109, 109 }));
                grid.Children().Append(rect);
            }

            for (int i = 0; i < 3; ++i)
            {
                Primitives::TickBar ticks;
                ticks.Name(vert ? (i == 0 ? L"LeftTickBar" : i == 1 ? L"VerticalInlineTickBar" : L"RightTickBar") :
                    (i == 0 ? L"TopTickBar" : i == 1 ? L"HorizontalInlineTickBar" : L"BottomTickBar"));
                if (vert)
                {
                    ticks.Width(4);
                    ticks.HorizontalAlignment(i == 0 ? Xaml::HorizontalAlignment::Left :
                        i == 1 ? Xaml::HorizontalAlignment::Center : Xaml::HorizontalAlignment::Right);
                }
                else
                {
                    ticks.Height(4);
                    ticks.VerticalAlignment(i == 0 ? Xaml::VerticalAlignment::Top :
                        i == 1 ? Xaml::VerticalAlignment::Center : Xaml::VerticalAlignment::Bottom);
                }
                ticks.Fill(Media::SolidColorBrush(Color{ 255, 120, 120, 120 }));
                ticks.IsHitTestVisible(false);
                grid.Children().Append(ticks);
            }

            Primitives::Thumb thumb;
            thumb.Name(vert ? L"VerticalThumb" : L"HorizontalThumb");
            thumb.Width(vert ? 24 : 8);
            thumb.Height(vert ? 8 : 24);
            thumb.CornerRadius({ 4, 4, 4, 4 });
            thumb.Background(Media::SolidColorBrush(Color{ 255, 0, 103, 192 }));
            thumb.IsTabStop(false);
            thumb.HorizontalAlignment(vert ? Xaml::HorizontalAlignment::Center : Xaml::HorizontalAlignment::Left);
            thumb.VerticalAlignment(vert ? Xaml::VerticalAlignment::Top : Xaml::VerticalAlignment::Center);
            grid.Children().Append(thumb);
        }
        return panel;
    }

    void Slider::attach(Track& part, bool vert)
    {
        auto grid = GetTemplateChild(vert ? L"VerticalTemplate" : L"HorizontalTemplate").try_as<Controls::Grid>();
        auto thumb = GetTemplateChild(vert ? L"VerticalThumb" : L"HorizontalThumb").try_as<Primitives::Thumb>();
        part.decrease = GetTemplateChild(vert ? L"VerticalDecreaseRect" : L"HorizontalDecreaseRect").try_as<Element>();
        part.grid = grid;
        part.thumb = thumb;
        auto resized = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto slider = weak.get()) slider->update_track();
        };
        if (grid) part.resized = grid.SizeChanged(auto_revoke, resized);
        if (!thumb) return;
        part.thumbResized = thumb.SizeChanged(auto_revoke, resized);
        part.started = thumb.DragStarted(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto slider = weak.get(); slider && slider->enabled())
            {
                slider->Focus(Xaml::FocusState::Pointer);
                slider->m_dragging = true;
                slider->m_dragValue = slider->Value();
                slider->update_state(true);
            }
        });
        part.delta = thumb.DragDelta(auto_revoke, [weak = get_weak()](auto const&, Primitives::DragDeltaEventArgs const& e)
        {
            if (auto slider = weak.get(); slider && slider->m_dragging)
            {
                double delta = slider->vertical() ? e.VerticalChange() : e.HorizontalChange();
                auto change = delta * (slider->Maximum() - slider->Minimum()) / slider->length();
                slider->m_dragValue += slider->reversed() ? -change : change;
                slider->move(slider->m_dragValue);
            }
        });
        part.completed = thumb.DragCompleted(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto slider = weak.get(); slider && slider->m_dragging) slider->finish();
        });

        auto custom = Controls::ToolTipService::GetToolTip(thumb);
        auto tip = custom.try_as<Controls::ToolTip>();
        if (!custom)
        {
            tip = Controls::ToolTip{};
            tip.Placement(vert ? (GetSystemMetrics(SM_MENUDROPALIGNMENT) ? Primitives::PlacementMode::Right :
                Primitives::PlacementMode::Left) : Primitives::PlacementMode::Top);
            tip.Content(Controls::TextBlock{});
            Controls::ToolTipService::SetToolTip(thumb, tip);
            part.defaultTip = true;
        }
        part.tip = tip;
    }

    void Slider::OnApplyTemplate()
    {
        RangeBase::OnApplyTemplate();
        attach(m_horizontal, false);
        attach(m_vertical, true);
        update_track();
    }

    void Slider::update_tip()
    {
        for (auto part : { &m_horizontal, &m_vertical })
        {
            auto tip = part->tip.get();
            if (!tip) continue;
            tip.IsEnabled(IsThumbToolTipEnabled());
            bool show = part == &track() && enabled() && Visibility() == Xaml::Visibility::Visible &&
                IsThumbToolTipEnabled() && (m_dragging || m_pointer || FocusState() == Xaml::FocusState::Keyboard);
            if (part->defaultTip)
            {
                hstring text;
                if (auto converter = ThumbToolTipValueConverter())
                    text = mux::runtime::item_text(converter.Convert(box_value(Value()),
                        { L"String", winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive }, nullptr, Language()));
                else
                {
                    auto stepSize = StepFrequency();
                    int precision = 0;
                    while (precision < 4 && std::abs(std::fmod(stepSize, 1.)) > .00001)
                    {
                        ++precision;
                        stepSize *= 10.;
                    }
                    wchar_t buffer[330]{};
                    swprintf_s(buffer, L"%.*f", precision, Value());
                    text = buffer;
                }
                if (auto block = tip.Content().try_as<Controls::TextBlock>()) block.Text(text);
            }
            tip.IsOpen(show);
        }
    }

    void Slider::update_track()
    {
        auto& part = track();
        auto grid = part.grid.get();
        if (!grid) return;
        auto bar = part.decrease.get();
        double range = Maximum() - Minimum();
        auto ratio = range > 0. ? std::clamp((IntermediateValue() - Minimum()) / range, 0., 1.) : 0.;
        auto distance = length();
        auto amount = ratio * distance;
        if (UseLayoutRounding() && layoutScale > 0) amount = std::round(amount * layoutScale) / layoutScale;
        bool flip = reversed();
        if (!Template())
        {
            if (auto thumb = part.thumb.get())
            {
                auto offset = flip ? distance - amount : amount;
                thumb.Margin(vertical() ? Xaml::Thickness{ 0, offset, 0, 0 } : Xaml::Thickness{ offset, 0, 0, 0 });
            }
            amount += thumb_length() * .5;
            if (bar)
            {
                if (vertical()) bar.VerticalAlignment(flip ? Xaml::VerticalAlignment::Bottom : Xaml::VerticalAlignment::Top);
                else bar.HorizontalAlignment(flip ? Xaml::HorizontalAlignment::Right : Xaml::HorizontalAlignment::Left);
            }
        }
        else
        {
            Xaml::GridLength star{ 1, Xaml::GridUnitType::Star }, automatic{ 1, Xaml::GridUnitType::Auto };
            if (vertical())
            {
                auto rows = grid.RowDefinitions();
                if (rows.Size() == 3 || rows.Size() == 4)
                {
                    int last = static_cast<int>(rows.Size()) - 1;
                    rows.GetAt(0).Height(flip ? star : automatic);
                    rows.GetAt(last).Height(flip ? automatic : star);
                    if (bar) Controls::Grid::SetRow(bar, flip ? last : 0);
                }
            }
            else
            {
                auto columns = grid.ColumnDefinitions();
                if (columns.Size() == 3 || columns.Size() == 4)
                {
                    int last = static_cast<int>(columns.Size()) - 1;
                    columns.GetAt(0).Width(flip ? star : automatic);
                    columns.GetAt(last).Width(flip ? automatic : star);
                    if (bar) Controls::Grid::SetColumn(bar, flip ? last : 0);
                }
            }
        }
        if (bar)
        {
            if (vertical()) bar.Height(amount);
            else bar.Width(amount);
        }
    }

    void Slider::update_state(bool transitions)
    {
        if (!applied) return;
        auto control = self().as<Controls::Control>();
        auto state = [&](hstring const& value) { VisualStateManager::GoToState(control, value, transitions); };
        state(!enabled() ? L"Disabled" : (m_pointer || m_dragging) ? L"Pressed" : m_over ? L"PointerOver" : L"Normal");
        state(enabled() && FocusState() != Xaml::FocusState::Unfocused ? L"Focused" : L"Unfocused");
        state(!IsFocusEngaged() ? L"FocusDisengaged" : vertical() ? L"FocusEngagedVertical" : L"FocusEngagedHorizontal");
        bool left = false;
#ifdef MUX_PRERELEASE
        left = HeaderPlacement() == Controls::ControlHeaderPlacement::Left;
        state(left ? L"LeftHeader" : L"TopHeader");
#endif
        auto visible = [](bool show) { return show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed; };
        if (auto header = GetTemplateChild(L"HeaderContentPresenter").try_as<Element>())
        {
            header.Visibility(visible(Header() || HeaderTemplate()));
            if (!Template())
            {
                Controls::Grid::SetColumn(header, left ? 0 : 1);
                Controls::Grid::SetRow(header, left ? 1 : 0);
            }
        }
        if (auto grid = m_horizontal.grid.get()) grid.Visibility(visible(!vertical()));
        if (auto grid = m_vertical.grid.get()) grid.Visibility(visible(vertical()));
        for (auto part : { &m_horizontal, &m_vertical })
        {
            if (auto thumb = part->thumb.get()) thumb.IsEnabled(enabled());
        }
        using Placement = Primitives::TickPlacement;
        auto placement = TickPlacement();
        auto ticks = [&](wchar_t const* name, Placement location)
        {
            if (auto bar = GetTemplateChild(name).try_as<Primitives::TickBar>())
                bar.Visibility(visible(placement == location || (placement == Placement::Outside && location != Placement::Inline)));
        };
        ticks(L"TopTickBar", Placement::TopLeft);
        ticks(L"LeftTickBar", Placement::TopLeft);
        ticks(L"BottomTickBar", Placement::BottomRight);
        ticks(L"RightTickBar", Placement::BottomRight);
        ticks(L"HorizontalInlineTickBar", Placement::Inline);
        ticks(L"VerticalInlineTickBar", Placement::Inline);
        update_tip();
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/Slider/Slider.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Slider::Slider()
    {
        initialize(MaximumDescriptor, box_value(100.));
        initialize(SmallChangeDescriptor, box_value(1.));
        initialize(LargeChangeDescriptor, box_value(10.));
        initialize(IsFocusEngagementEnabledDescriptor, box_value(true));
    }

    Slider::Peer Slider::OnCreateAutomationPeer()
    {
        return Automation::Peers::SliderAutomationPeer(self().as<Controls::Slider>());
    }

    bool Slider::reversed()
    {
        return IsDirectionReversed() != (vertical() || FlowDirection() == Xaml::FlowDirection::RightToLeft);
    }

    double Slider::thumb_length()
    {
        if (auto thumb = track().thumb.get()) return vertical() ? thumb.ActualHeight() : thumb.ActualWidth();
        return 0;
    }

    double Slider::length()
    {
        auto grid = track().grid.get();
        auto size = grid ? grid.RenderSize() : RenderSize();
        return std::max(1., (vertical() ? size.Height : size.Width) - thumb_length());
    }

    // A partial final interval may end at Maximum. At an exact tie prefer the lower step.
    double Slider::closest(double stepSize, double value)
    {
        value = std::clamp(value, Minimum(), Maximum());
        if (!(stepSize > 0.) || !std::isfinite(value / stepSize)) return value;
        auto high = std::min(Maximum(), std::ceil(value / stepSize) * stepSize);
        auto low = std::max(Minimum(), std::floor(value / stepSize) * stepSize);
        return high - value < value - low ? high : low;
    }

    void Slider::step(bool forward)
    {
        double delta = SnapsTo() == Primitives::SliderSnapsTo::Ticks ? TickFrequency() : SmallChange();
        if (delta <= 0.) return;
        auto value = Value();
        if (!forward && value == Maximum() && std::fmod(value, delta) != 0.)
            Value(std::max(Minimum(), std::floor(value / delta) * delta));
        else Value(closest(delta, value + (forward ? delta : -delta)));
    }

    void Slider::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (!enabled() || e.Handled()) return;
        auto key = e.OriginalKey();
        bool invert = (FlowDirection() == Xaml::FlowDirection::RightToLeft) != IsDirectionReversed();
        if (key == Key::Left || (!vertical() && (key == Key::GamepadDPadLeft || key == Key::GamepadLeftThumbstickLeft)))
            step(invert);
        else if (key == Key::Right || (!vertical() && (key == Key::GamepadDPadRight || key == Key::GamepadLeftThumbstickRight)))
            step(!invert);
        else if (key == Key::Up || (vertical() && (key == Key::GamepadDPadUp || key == Key::GamepadLeftThumbstickUp)))
            step(!IsDirectionReversed());
        else if (key == Key::Down || (vertical() && (key == Key::GamepadDPadDown || key == Key::GamepadLeftThumbstickDown)))
            step(IsDirectionReversed());
        else if (key == Key::Home || key == Key::GamepadLeftShoulder) Value(Minimum());
        else if (key == Key::End || key == Key::GamepadRightShoulder) Value(Maximum());
        else return;
        if (FocusState() != Xaml::FocusState::Keyboard) Focus(Xaml::FocusState::Keyboard);
        e.Handled(true);
    }

    void Slider::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (!IsFocusEngagementEnabled() || !enabled() || e.Handled()) return;
        auto key = e.OriginalKey();
        if (key == Key::GamepadA && !IsFocusEngaged())
        {
            IsFocusEngaged(true);
            e.Handled(true);
        }
        else if (IsFocusEngaged() && (key == Key::GamepadA || key == Key::GamepadB))
        {
            m_disengagedWithA = key == Key::GamepadA;
            if (m_disengagedWithA) m_preEngagement.reset();
            IsFocusEngaged(false);
            e.Handled(true);
        }
    }

    void Slider::OnPreviewKeyUp(Input::KeyRoutedEventArgs const& e)
    {
        if (e.OriginalKey() == Key::GamepadA && std::exchange(m_disengagedWithA, false)) e.Handled(true);
    }

    void Slider::move(double value)
    {
        if (!std::isfinite(value)) return;
        auto intermediate = std::clamp(value, Minimum(), Maximum());
        auto previous = std::exchange(m_processing, true);
        try
        {
            IntermediateValue(intermediate);
            auto frequency = SnapsTo() == Primitives::SliderSnapsTo::Ticks ? TickFrequency() : StepFrequency();
            auto snapped = closest(frequency, intermediate);
            if (snapped != Value()) Value(snapped);
        }
        catch (...) { m_processing = previous; throw; }
        m_processing = previous;
    }

    void Slider::move_to(Input::PointerRoutedEventArgs const& e)
    {
        auto grid = track().grid.get();
        auto point = e.GetCurrentPoint(grid ? grid.as<Visual>() : self()).Position();
        auto fraction = ((vertical() ? point.Y : point.X) - thumb_length() * .5) / length();
        move(Minimum() + (reversed() ? 1. - fraction : fraction) * (Maximum() - Minimum()));
    }

    void Slider::OnPointerEntered(Input::PointerRoutedEventArgs const&) { m_over = true; update_state(true); }
    void Slider::OnPointerExited(Input::PointerRoutedEventArgs const&) { m_over = false; update_state(true); }

    void Slider::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (!enabled() || e.Handled() || m_pointer || m_dragging || !e.GetCurrentPoint(nullptr).Properties().IsLeftButtonPressed()) return;
        // Header presenters and other elements outside the track must not change the value.
        if (auto container = GetTemplateChild(L"SliderContainer").try_as<Visual>())
        {
            auto source = e.OriginalSource().try_as<Visual>();
            while (source && source != container) source = node(source).visual_parent();
            if (!source) return;
        }
        Focus(Xaml::FocusState::Pointer);
        if (!CapturePointer(e.Pointer())) return;
        e.Handled(true);
        m_pointer = e.Pointer().PointerId();
        move_to(e);
        update_state(true);
    }

    void Slider::OnPointerMoved(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointer == e.Pointer().PointerId())
        {
            e.Handled(true);
            move_to(e);
        }
    }

    void Slider::finish()
    {
        bool captured = m_pointer.has_value();
        m_pointer.reset();
        m_dragging = false;
        if (captured) ReleasePointerCaptures();
        IntermediateValue(Value());
        update_state(true);
    }

    void Slider::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointer == e.Pointer().PointerId())
        {
            e.Handled(true);
            finish();
        }
    }

    void Slider::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointer == e.Pointer().PointerId()) finish();
    }

    void Slider::OnPointerCanceled(Input::PointerRoutedEventArgs const& e) { OnPointerCaptureLost(e); }

    void Slider::changing_root(bool live)
    {
        if (!live)
        {
            m_over = false;
            if (m_pointer || m_dragging) finish();
            if (auto tip = track().tip.get()) tip.IsOpen(false);
        }
        RangeBase::changing_root(live);
    }

    void Slider::replacing(Property const& key, Object const& old, Object const& next)
    {
        if ((&key == &MinimumDescriptor || &key == &MaximumDescriptor || &key == &SmallChangeDescriptor ||
            &key == &LargeChangeDescriptor || &key == &ValueDescriptor) && !std::isfinite(unbox_value<double>(next)))
            throw hresult_invalid_argument();
        RangeBase::replacing(key, old, next);
    }

    // Retain the requested base values so that expanding the range can restore them.
    void Slider::constrain(Property const* changing, Object const& old)
    {
        if (m_constraining) return;
        m_constraining = true;
        if (changing == &ValueDescriptor) m_previousValue = old;
        if (changing == &MaximumDescriptor) m_previousMaximum = old;
        try
        {
            auto maximum = unbox_value<double>(GetAnimationBaseValue(MaximumProperty()));
            update(MaximumDescriptor, Source::Coercion, maximum < Minimum() ? std::optional{ box_value(Minimum()) } : std::nullopt);
            auto requested = unbox_value<double>(GetAnimationBaseValue(ValueProperty()));
            auto value = std::clamp(requested, Minimum(), Maximum());
            update(ValueDescriptor, Source::Coercion, requested != value ? std::optional{ box_value(value) } : std::nullopt);
        }
        catch (...)
        {
            m_constraining = false;
            m_previousValue = m_previousMaximum = nullptr;
            throw;
        }
        m_constraining = false;
        m_previousValue = m_previousMaximum = nullptr;
    }

    void Slider::local_write(Property const& key, bool clear)
    {
        RangeBase::local_write(key, clear);
        if (&key == &MaximumDescriptor || &key == &ValueDescriptor) constrain();
    }

    void Slider::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            if (auto tip = track().tip.get()) tip.IsOpen(false);
            m_horizontal = {};
            m_vertical = {};
            if (m_pointer || m_dragging) finish();
        }
        bool range = &key == &ValueDescriptor || &key == &MaximumDescriptor || &key == &MinimumDescriptor;
        if (range && !m_constraining)
        {
            constrain(&key, old);
            if ((&key == &ValueDescriptor && Value() != unbox_value<double>(next)) ||
                (&key == &MaximumDescriptor && Maximum() != unbox_value<double>(next))) return;
        }
        auto before = &key == &ValueDescriptor && m_previousValue ? std::exchange(m_previousValue, nullptr) :
            &key == &MaximumDescriptor && m_previousMaximum ? std::exchange(m_previousMaximum, nullptr) : old;
        if (range && key.equal(before, next)) return;
        if (&key == &ValueDescriptor && !m_processing) IntermediateValue(Value());
        RangeBase::replaced(key, before, next);
        if (range)
        {
            if (auto current = peer.get(); current && Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
            {
                using Ids = Automation::RangeValuePatternIdentifiers;
                auto property = &key == &MinimumDescriptor ? Ids::MinimumProperty() :
                    &key == &MaximumDescriptor ? Ids::MaximumProperty() : Ids::ValueProperty();
                current.RaisePropertyChangedEvent(property, before, next);
            }
        }
        if (&key == &IsFocusEngagedDescriptor)
        {
            if (IsFocusEngaged()) m_preEngagement = Value();
            else if (auto before = std::exchange(m_preEngagement, std::nullopt)) Value(*before);
        }
        if (&key == &FocusStateDescriptor && FocusState() == Xaml::FocusState::Unfocused && IsFocusEngaged())
            IsFocusEngaged(false);
        if (&key == &IsEnabledDescriptor || &key == &VisibilityDescriptor)
        {
            if (!enabled() || Visibility() != Xaml::Visibility::Visible)
            {
                m_over = false;
                if (m_pointer || m_dragging) finish();
            }
        }
        if (range || &key == &IntermediateValueDescriptor || &key == &IsDirectionReversedDescriptor ||
            &key == &FlowDirectionDescriptor || &key == &OrientationDescriptor || &key == &TickFrequencyDescriptor)
            update_track();
        if (range || &key == &StepFrequencyDescriptor || &key == &ThumbToolTipValueConverterDescriptor ||
            &key == &IsThumbToolTipEnabledDescriptor) update_tip();
        if (&key == &OrientationDescriptor || &key == &IsEnabledDescriptor || &key == &FocusStateDescriptor ||
            &key == &IsFocusEngagedDescriptor || &key == &VisibilityDescriptor || &key == &TickPlacementDescriptor ||
            &key == &HeaderDescriptor || &key == &HeaderTemplateDescriptor
#ifdef MUX_PRERELEASE
            || &key == &HeaderPlacementDescriptor
#endif
            ) update_state(true);
    }

    double Slider::DefaultStepFrequency() { return 1.; }

    Controls::Orientation Slider::DefaultOrientation() { return Controls::Orientation::Horizontal; }

    Primitives::SliderSnapsTo Slider::DefaultSnapsTo() { return Primitives::SliderSnapsTo::StepValues; }

    Primitives::TickPlacement Slider::DefaultTickPlacement() { return Primitives::TickPlacement::Inline; }

    bool Slider::DefaultIsThumbToolTipEnabled() { return true; }

    bool Slider::vertical() { return Orientation() == Controls::Orientation::Vertical; }

    Slider::Track& Slider::track() { return vertical() ? m_vertical : m_horizontal; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_SLIDER
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.cpp"
#undef WINUI_XAML_SLIDER
}
#endif

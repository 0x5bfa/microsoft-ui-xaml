// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Slider/Slider.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.mux.h"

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
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    collections::IVector<SliderAutomationPeer::Peer> SliderAutomationPeer::GetChildrenCore()
    {
        using Node = Xaml::implementation::UIElement;
        auto result = single_threaded_vector<Peer>();
        auto slider = Owner().try_as<Controls::Slider>();
        if (!slider) return result;
        auto control = get_self<Controls::implementation::Slider>(slider);
        auto horizontal = control->GetTemplateChild(L"HorizontalTemplate").try_as<Xaml::UIElement>();
        auto vertical = control->GetTemplateChild(L"VerticalTemplate").try_as<Xaml::UIElement>();
        // Only the active track and its thumb belong in the automation tree.
        auto append = [&](auto&& visit, Xaml::UIElement const& parent) -> void
        {
            for (auto const& child : Node::node(parent).children())
            {
                if ((child == horizontal || child == vertical) && child.Visibility() != Xaml::Visibility::Visible) continue;
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(child)) result.Append(peer);
                else visit(visit, child);
            }
        };
        append(append, slider);
        return result;
    }
}

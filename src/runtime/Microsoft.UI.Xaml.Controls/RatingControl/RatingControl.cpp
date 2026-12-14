// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RatingControl/RatingControl.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RatingControlAutomationPeer/RatingControlAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include <winrt/Windows.Globalization.NumberFormatting.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using AP = Automation::AutomationProperties;
        using Key = winrt::Windows::System::VirtualKey;
        constexpr float noPointer = -100;
        constexpr double captionSpacing = 12;
    }

    RatingControl::RatingControl()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::RatingControl>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    RatingControl::Visual RatingControl::default_content()
    {
        m_defaultContent = true;
        if (!ItemInfo() && ReadLocalValue(ItemInfoProperty()) == Xaml::DependencyProperty::UnsetValue())
        {
            auto value = resource(L"MUX_RatingControlDefaultFontInfo");
            if (value) initialize(ItemInfoDescriptor, *value);
            else
            {
                Controls::RatingItemFontInfo info;
                info.Glyph(L"\xE735");
                info.UnsetGlyph(L"\xE734");
                initialize(ItemInfoDescriptor, info);
            }
        }
        initialize(IsFocusEngagementEnabledDescriptor, box_value(true));
        initialize(MinHeightDescriptor, box_value(32.0));
        initialize(FocusVisualMarginDescriptor, box_value(Xaml::Thickness{ -8, -7, -8, 0 }));
        initialize(FontFamilyDescriptor, Media::FontFamily(L"Segoe Fluent Icons"));

        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        grid.Name(L"LayoutRoot");
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        Panel content;
        content.Name(L"CaptionStackPanel");
        content.Orientation(Controls::Orientation::Horizontal);
        content.Margin({ -20, -20, -20, -20 });
        grid.Children().Append(content);
        Panel background;
        background.Name(L"RatingBackgroundStackPanel");
        background.Orientation(Controls::Orientation::Horizontal);
        background.Background(Media::SolidColorBrush(winrt::Windows::UI::Color{}));
        background.Margin({ 20, 20, 0, 20 });
        background.RenderTransform(Media::TranslateTransform{});
        content.Children().Append(background);
        Controls::TextBlock caption;
        caption.Name(L"Caption");
        caption.VerticalAlignment(Xaml::VerticalAlignment::Center);
        caption.Margin({ 4, 0, 20, 0 });
        caption.FontSize(12);
        caption.IsHitTestVisible(false);
        AP::SetAccessibilityView(caption, Automation::Peers::AccessibilityView::Raw);
        AP::SetName(caption, L"RatingCaption");
        template_binding(caption, Controls::TextBlock::TextProperty(), CaptionProperty());
        template_binding(caption, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
        content.Children().Append(caption);

        Controls::ContentPresenter presenter;
        presenter.Name(L"ForegroundContentPresenter");
        presenter.IsHitTestVisible(false);
        Panel hostPanel;
        hostPanel.Orientation(Controls::Orientation::Horizontal);
        hostPanel.Margin({ -40, -40, -40, -40 });
        Panel foreground;
        foreground.Name(L"RatingForegroundStackPanel");
        foreground.Orientation(Controls::Orientation::Horizontal);
        foreground.IsHitTestVisible(false);
        foreground.Margin({ 40, 40, 40, 40 });
        foreground.RenderTransform(Media::TranslateTransform{});
        hostPanel.Children().Append(foreground);
        presenter.Content(hostPanel);
        grid.Children().Append(presenter);
        return grid;
    }

    void RatingControl::Disconnect()
    {
        m_entered.revoke();
        m_moved.revoke();
        m_pressed.revoke();
        m_released.revoke();
        m_exited.revoke();
        m_canceled.revoke();
        m_lost.revoke();
        m_resized.revoke();
        m_captionSize.revoke();
        m_engaged.revoke();
        m_disengaged.revoke();
        if (auto panel = m_background.get(); panel && m_captured) panel.ReleasePointerCaptures();
        m_down = m_pointerOver = m_captured = false;
        m_background = nullptr;
        m_foreground = nullptr;
        m_caption = nullptr;
        m_parameters = nullptr;
    }

    void RatingControl::OnApplyTemplate()
    {
        Disconnect();
        auto weak = get_weak();
        if (auto caption = GetTemplateChild(L"Caption").try_as<Controls::TextBlock>())
        {
            m_caption = caption;
            m_captionSize = caption.SizeChanged(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto rating = weak.get()) rating->StampOutRatingItems();
            });
        }
        if (auto panel = GetTemplateChild(L"RatingBackgroundStackPanel").try_as<Panel>())
        {
            m_background = panel;
            auto forward = [weak](auto method)
            {
                return [weak, method](auto const&, PointerArgs const& args)
                {
                    if (auto rating = weak.get()) ((*rating).*method)(args);
                };
            };
            m_entered = panel.PointerEntered(auto_revoke, forward(&RatingControl::HandlePointerEntered));
            m_moved = panel.PointerMoved(auto_revoke, forward(&RatingControl::HandlePointerMoved));
            m_pressed = panel.PointerPressed(auto_revoke, forward(&RatingControl::HandlePointerPressed));
            m_released = panel.PointerReleased(auto_revoke, forward(&RatingControl::HandlePointerReleased));
            auto leave = [weak](bool canceled, bool lost)
            {
                return [weak, canceled, lost](auto const&, PointerArgs const& args)
                {
                    if (auto rating = weak.get()) rating->HandlePointerExited(args, canceled, lost);
                };
            };
            m_exited = panel.PointerExited(auto_revoke, leave(false, false));
            m_canceled = panel.PointerCanceled(auto_revoke, leave(true, false));
            m_lost = panel.PointerCaptureLost(auto_revoke, leave(false, true));
        }
        if (auto panel = GetTemplateChild(L"RatingForegroundStackPanel").try_as<Panel>()) m_foreground = panel;
        auto control = self().as<Controls::Control>();
        m_resized = control.SizeChanged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto rating = weak.get()) rating->ResetControlSize();
        });
        m_engaged = control.FocusEngaged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto rating = weak.get()) rating->Engage();
        });
        m_disengaged = control.FocusDisengaged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto rating = weak.get()) rating->Disengage();
        });
        if (auto comp = Media::CompositionTarget::GetCompositorForCurrentThread())
        {
            m_parameters = comp.CreatePropertySet();
            m_parameters.InsertScalar(L"starsScaleFocalPoint", noPointer);
            m_parameters.InsertScalar(L"pointerScalar", 0.8f);
        }
        StampOutRatingItems();
    }

    void RatingControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            Disconnect();
            m_defaultContent = false;
        }
        Control::replaced(key, old, next);
        if (&key == &MaxRatingDescriptor)
        {
            // Commit the corrected maximum before re-entering either value setter.
            if (MaxRating() < 1) return MaxRating(1);
            if (Value() > MaxRating()) Value(MaxRating());
            if (PlaceholderValue() > MaxRating()) PlaceholderValue(MaxRating());
            StampOutRatingItems();
        }
        else if (&key == &PlaceholderValueDescriptor || &key == &ValueDescriptor)
        {
            bool placeholder = &key == &PlaceholderValueDescriptor;
            double value = unbox_value<double>(next);
            double corrected = value < 0 ? -1.0 : std::clamp(value, placeholder ? 0.0 : 1.0, double(std::max(1, MaxRating())));
            if (!std::isnan(value) && corrected != value)
                return SetValue(placeholder ? PlaceholderValueProperty() : ValueProperty(), box_value(corrected));
            if (auto current = peer.get(); !placeholder && current)
            {
                auto previous = box_value(std::max(0.0, unbox_value<double>(old)));
                auto updated = box_value(std::max(0.0, value));
                current.RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::ValueProperty(), previous, updated);
                current.RaisePropertyChangedEvent(Automation::RangeValuePatternIdentifiers::ValueProperty(), previous, updated);
            }
            UpdateAppearance();
        }
        else if (&key == &ItemInfoDescriptor || &key == &FontFamilyDescriptor) StampOutRatingItems();
        else if (&key == &CaptionDescriptor) ResetControlSize();
        else if (&key == &IsEnabledDescriptor || &key == &IsReadOnlyDescriptor)
        {
            if (IsReadOnly() || !IsEnabled())
            {
                m_pointerOver = m_down = false;
                if (auto panel = m_background.get(); panel && m_captured) panel.ReleasePointerCaptures();
                if (m_parameters) m_parameters.InsertScalar(L"starsScaleFocalPoint", noPointer);
            }
            UpdateAppearance();
        }
    }

    hstring RatingControl::Glyph(State state)
    {
        auto info = ItemInfo().as<Controls::RatingItemFontInfo>();
        hstring glyph;
        switch (state)
        {
        case State::Disabled: glyph = info.DisabledGlyph(); break;
        case State::PointerOverSet: glyph = info.PointerOverGlyph(); break;
        case State::PointerOverPlaceholder:
            glyph = info.PointerOverPlaceholderGlyph();
            if (glyph.empty()) glyph = info.PlaceholderGlyph();
            break;
        case State::Placeholder: glyph = info.PlaceholderGlyph(); break;
        case State::Unset: glyph = info.UnsetGlyph(); break;
        default: break;
        }
        return glyph.empty() ? info.Glyph() : glyph;
    }

    Media::ImageSource RatingControl::ImageSourceFor(State state)
    {
        auto info = ItemInfo().as<Controls::RatingItemImageInfo>();
        Media::ImageSource image{ nullptr };
        switch (state)
        {
        case State::Disabled: image = info.DisabledImage(); break;
        case State::PointerOverSet: image = info.PointerOverImage(); break;
        case State::PointerOverPlaceholder:
            image = info.PointerOverPlaceholderImage();
            if (!image) image = info.PlaceholderImage();
            break;
        case State::Placeholder: image = info.PlaceholderImage(); break;
        case State::Unset: image = info.UnsetImage(); break;
        default: break;
        }
        return image ? image : info.Image();
    }

    void RatingControl::Customize(Visual const& item, State state)
    {
        if (auto text = item.try_as<Controls::TextBlock>())
        {
            text.FontFamily(FontFamily());
            text.FontSize(m_fontSize);
            text.Text(Glyph(state));
        }
        else if (auto image = item.try_as<Controls::Image>())
        {
            image.Source(ImageSourceFor(state));
            image.Width(m_fontSize);
            image.Height(m_fontSize);
        }
    }

    void RatingControl::ApplyScale(Visual const& item, int index)
    {
        item.CenterPoint({ 16, 16, 0 });
        item.Scale({ 0.5f, 0.5f, 1 });
        if (!m_parameters) return;
        auto target = Hosting::ElementCompositionPreview::GetElementVisual(item);
        auto animation = target.Compositor().CreateExpressionAnimation(
            L"max((-0.0005 * shared.pointerScalar * ((starCenterX - shared.starsScaleFocalPoint) * "
            L"(starCenterX - shared.starsScaleFocalPoint))) + shared.pointerScalar, 0.5)");
        animation.SetScalarParameter(L"starCenterX", static_cast<float>(m_scaledSize * 0.5 * (index + 0.5) + index * m_spacing));
        animation.SetReferenceParameter(L"shared", m_parameters);
        target.StartAnimation(L"Scale.X", animation);
        target.StartAnimation(L"Scale.Y", animation);
    }

    void RatingControl::Populate(Panel const& panel, State state)
    {
        auto children = panel.Children();
        children.Clear();
        bool glyph = !!ItemInfo().try_as<Controls::RatingItemFontInfo>();
        if (!glyph && !ItemInfo().try_as<Controls::RatingItemImageInfo>()) return;
        bool background = state == State::Unset;
        auto key = glyph ? (background ? L"BackgroundGlyphDefaultTemplate" : L"ForegroundGlyphDefaultTemplate") :
            (background ? L"BackgroundImageDefaultTemplate" : L"ForegroundImageDefaultTemplate");
        auto value = resource(key);
        auto blueprint = value ? value->try_as<Xaml::DataTemplate>() : nullptr;
        for (int i = 0; i < MaxRating(); ++i)
        {
            Visual item{ nullptr };
            if (blueprint) item = blueprint.LoadContent().as<Visual>();
            else
            {
                if (glyph) item = Controls::TextBlock{};
                else item = Controls::Image{};
                item.as<Element>().Margin({ -8, -8, 0, 0 });
                AP::SetAccessibilityView(item, Automation::Peers::AccessibilityView::Raw);
                if (background && glyph)
                    item.as<Element>().SetThemeResourceBinding(Controls::TextBlock::ForegroundProperty(), L"RatingControlUnselectedForeground");
            }
            Customize(item, state);
            children.Append(item);
            ApplyScale(item, i);
        }
    }

    void RatingControl::StampOutRatingItems()
    {
        auto background = m_background.get();
        auto foreground = m_foreground.get();
        if (!background || !foreground) return;
        auto number = [&](hstring const& key, double fallback)
        {
            auto value = resource(key);
            return value ? unbox_value_or<double>(*value, fallback) : fallback;
        };
        m_fontSize = number(L"RatingControlFontSizeForRendering", 32);
        m_spacing = number(L"RatingControlItemSpacing", 8);
        m_scaledSize = m_fontSize;
        if (ItemInfo().try_as<Controls::RatingItemFontInfo>())
        {
            Controls::TextBlock sample;
            Customize(sample, State::Set);
            sample.Measure({ INFINITY, INFINITY });
            if (sample.DesiredSize().Width > 0) m_scaledSize = sample.DesiredSize().Width;
        }
        Populate(background, State::Unset);
        Populate(foreground, State::Set);
        if (foreground.Children().Size())
        {
            auto first = foreground.Children().GetAt(0);
            first.Measure({ INFINITY, INFINITY });
            double extra = first.DesiredSize().Width - m_scaledSize / 2;
            background.Spacing(m_spacing - extra);
            foreground.Spacing(m_spacing - extra);
            if (auto caption = m_caption.get())
            {
                auto margin = caption.Margin();
                margin.Left = captionSpacing - extra;
                caption.Margin(margin);
            }
        }
        UpdateAppearance();
    }

    void RatingControl::UpdateAppearance()
    {
        auto foreground = m_foreground.get();
        if (!foreground) return;
        double value = 0;
        State state = State::Set;
        hstring name = L"Set";
        hstring brush = L"RatingControlSelectedForeground";
        if (m_pointerOver)
        {
            value = std::ceil(m_percentage * MaxRating());
            if (Value() == -1)
            {
                state = State::PointerOverPlaceholder;
                name = PlaceholderValue() == -1 ? L"PointerOverPlaceholder" : L"PointerOverUnselected";
                brush = L"RatingControl" + name + L"Foreground";
            }
            else
            {
                state = State::PointerOverSet;
                name = L"PointerOverSet";
            }
        }
        else if (Value() > -1) value = Value();
        else if (PlaceholderValue() > -1)
        {
            value = PlaceholderValue();
            state = State::Placeholder;
            name = L"Placeholder";
            brush = L"RatingControlPlaceholderForeground";
        }
        if (!IsEnabled())
        {
            state = State::Disabled;
            name = L"Disabled";
            brush = L"RatingControlDisabledSelectedForeground";
        }
        go_to_state(name, false);
        int index = 0;
        for (auto const& item : foreground.Children())
        {
            Customize(item, state);
            if (m_defaultContent)
                if (auto text = item.try_as<Controls::TextBlock>())
                    text.SetThemeResourceBinding(Controls::TextBlock::ForegroundProperty(), brush);
            auto fraction = std::clamp(value - index++, 0.0, 1.0);
            Media::RectangleGeometry clip;
            clip.Rect({ 0, 0, static_cast<float>(m_scaledSize * fraction), static_cast<float>(m_scaledSize) });
            item.Clip(clip);
        }
        ResetControlSize();
    }

    double RatingControl::RatingWidth()
    {
        return MaxRating() * (m_scaledSize / 2) + (MaxRating() - 1) * m_spacing;
    }

    void RatingControl::ResetControlSize()
    {
        if (!m_background.get()) return;
        double width = RatingWidth();
        if (auto caption = m_caption.get(); caption && !Caption().empty()) width += captionSpacing + caption.ActualWidth();
        Width(width);
        Height(m_fontSize);
        for (auto panel : { m_background.get(), m_foreground.get() })
            if (panel)
                if (auto translation = panel.RenderTransform().try_as<Media::TranslateTransform>())
                    translation.Y((ActualHeight() - m_scaledSize / 2) / 2);
    }

    void RatingControl::RaiseValueChanged()
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::RatingControl, Object>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.RatingControl.ValueChanged", self().as<Controls::RatingControl>(), nullptr);
    }

    void RatingControl::SetRatingTo(double rating, bool pointer)
    {
        rating = std::clamp(rating, 0.0, static_cast<double>(MaxRating()));
        if (Value() == -1 && rating == 0) return;
        if (!IsClearEnabled() && rating <= 0) Value(1);
        else if (rating == Value() && IsClearEnabled() && (rating != MaxRating() || pointer)) Value(-1);
        else Value(rating > 0 ? rating : -1);
        RaiseValueChanged();
    }

    void RatingControl::ChangeRatingBy(double change)
    {
        if (Value() == -1) SetRatingTo(InitialSetValue(), false);
        else SetRatingTo(change < 0 ? std::ceil(Value()) - 1 : std::floor(Value()) + 1, false);
    }

    void RatingControl::HandlePointerEntered(PointerArgs const& args)
    {
        if (IsReadOnly()) return;
        m_pointerOver = true;
        if (auto panel = m_background.get(); panel && panel.Children().Size())
            m_offset = panel.Children().GetAt(0).TransformToVisual(panel).TransformPoint({ 0, 0 }).X;
        HandlePointerMoved(args);
    }

    void RatingControl::HandlePointerMoved(PointerArgs const& args)
    {
        if (IsReadOnly()) return;
        if (auto panel = m_background.get())
        {
            auto x = args.GetCurrentPoint(panel).Position().X;
            m_percentage = (x - m_offset) / RatingWidth();
            if (m_parameters)
            {
                m_parameters.InsertScalar(L"starsScaleFocalPoint", x);
                m_parameters.InsertScalar(L"pointerScalar", args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch ? 1.0f : 0.8f);
            }
            UpdateAppearance();
            args.Handled(true);
        }
    }

    void RatingControl::HandlePointerPressed(PointerArgs const& args)
    {
        if (IsReadOnly()) return;
        if (auto panel = m_background.get())
        {
            m_down = true;
            m_captured = panel.CapturePointer(args.Pointer());
        }
    }

    void RatingControl::HandlePointerReleased(PointerArgs const& args)
    {
        auto panel = m_background.get();
        if (!panel) return;
        if (!IsReadOnly())
        {
            double x = args.GetCurrentPoint(panel).Position().X;
            SetRatingTo(std::ceil(x / RatingWidth() * MaxRating()), true);
            Xaml::implementation::ElementSoundPlayer::Play(Xaml::ElementSoundKind::Invoke);
        }
        m_down = false;
        if (std::exchange(m_captured, false)) panel.ReleasePointerCapture(args.Pointer());
        UpdateAppearance();
    }

    void RatingControl::HandlePointerExited(PointerArgs const& args, bool canceled, bool lost)
    {
        if (!lost) m_pointerOver = false;
        if (lost) m_captured = false;
        if (lost || canceled) m_down = false;
        if (!m_down)
        {
            if (auto panel = m_background.get(); panel && std::exchange(m_captured, false))
                panel.ReleasePointerCapture(args.Pointer());
            if (m_parameters && !lost) m_parameters.InsertScalar(L"starsScaleFocalPoint", noPointer);
            UpdateAppearance();
        }
        args.Handled(true);
    }

    void RatingControl::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled()) return;
        if (!IsReadOnly())
        {
            auto key = args.Key();
            auto original = args.OriginalKey();
            double direction = FlowDirection() == Xaml::FlowDirection::RightToLeft ? -1.0 : 1.0;
            if (original == Key::Up || original == Key::Down)
            {
                key = original == Key::Up ? Key::Right : Key::Left;
                direction = 1;
            }
            if (original == Key::GamepadDPadLeft || original == Key::GamepadDPadRight ||
                original == Key::GamepadLeftThumbstickLeft || original == Key::GamepadLeftThumbstickRight)
                Xaml::implementation::ElementSoundPlayer::Play(Xaml::ElementSoundKind::Focus);
            switch (key)
            {
            case Key::Left: ChangeRatingBy(-direction); args.Handled(true); break;
            case Key::Right: ChangeRatingBy(direction); args.Handled(true); break;
            case Key::Home: SetRatingTo(0, false); args.Handled(true); break;
            case Key::End: SetRatingTo(MaxRating(), false); args.Handled(true); break;
            default: break;
            }
        }
        Control::OnKeyDown(args);
    }

    void RatingControl::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || IsReadOnly() || !IsFocusEngaged() || !IsFocusEngagementEnabled()) return;
        auto key = args.OriginalKey();
        if (key != Key::GamepadA && key != Key::GamepadB) return;
        m_discard = false;
        if (key == Key::GamepadB) RestoreValue();
        m_beforeEngagement = -1;
        RemoveFocusEngagement();
        m_confirmed = key == Key::GamepadA;
        args.Handled(true);
    }

    void RatingControl::OnPreviewKeyUp(Input::KeyRoutedEventArgs const& args)
    {
        if (IsFocusEngagementEnabled() && args.OriginalKey() == Key::GamepadA && std::exchange(m_confirmed, false))
            args.Handled(true);
    }

    void RatingControl::Engage()
    {
        if (IsReadOnly()) return;
        m_discard = true;
        m_beforeEngagement = Value();
        if (m_beforeEngagement == -1)
        {
            Value(InitialSetValue());
            RaiseValueChanged();
        }
        Xaml::implementation::ElementSoundPlayer::Play(Xaml::ElementSoundKind::Invoke);
    }

    void RatingControl::RestoreValue()
    {
        if (Value() == m_beforeEngagement) return;
        Value(m_beforeEngagement);
        RaiseValueChanged();
    }

    void RatingControl::Disengage()
    {
        if (std::exchange(m_discard, false)) RestoreValue();
        m_beforeEngagement = -1;
        m_confirmed = false;
        Xaml::implementation::ElementSoundPlayer::Play(Xaml::ElementSoundKind::GoBack);
        if (m_parameters) m_parameters.InsertScalar(L"starsScaleFocalPoint", noPointer);
    }

    RatingControl::Peer RatingControl::OnCreateAutomationPeer()
    {
        return Automation::Peers::RatingControlAutomationPeer(self().as<Controls::RatingControl>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Controls::implementation::bar_resource;
    namespace formatting = winrt::Windows::Globalization::NumberFormatting;

    hstring RatingControlAutomationPeer::GetLocalizedControlTypeCore()
    {
        return bar_resource(L"RatingLocalizedControlType", L"Rating Slider");
    }

    AutomationPeer::Object RatingControlAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
        if (pattern == Pattern::RangeValue) return get_strong().as<Automation::Provider::IRangeValueProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    void RatingControlAutomationPeer::SetValue(hstring const& value)
    {
        formatting::DecimalFormatter formatter;
        if (auto parsed = formatter.ParseDouble(value)) SetValue(parsed.Value());
    }

    RatingControlAutomationPeer::RatingValue::operator hstring() const
    {
        bool placeholder = control.Value() == -1;
        double value = placeholder ? control.PlaceholderValue() : control.Value();
        if (value == -1) return bar_resource(L"RatingUnset", L"Rating Unset");
        auto format = placeholder ? bar_resource(L"CommunityRatingString", L"Community Rating, %1 of %2") :
            bar_resource(L"BasicRatingString", L"Rating, %1 of %2");
        formatting::DecimalFormatter formatter;
        formatting::SignificantDigitsNumberRounder rounder;
        auto hundredths = std::isfinite(value) ? static_cast<int64_t>(value * 100) : 0;
        int fraction = hundredths % 100 == 0 ? 0 : hundredths % 10 == 0 ? 1 : 2;
        int digits = fraction;
        for (auto integer = hundredths / 100; integer > 0; integer /= 10) ++digits;
        formatter.FractionDigits(fraction);
        rounder.SignificantDigits(std::max(1, digits));
        formatter.NumberRounder(rounder);
        auto text = formatter.FormatDouble(value);
        auto maximum = to_hstring(control.MaxRating());
        DWORD_PTR arguments[]{ reinterpret_cast<DWORD_PTR>(text.c_str()), reinterpret_cast<DWORD_PTR>(maximum.c_str()) };
        wchar_t* buffer{};
        auto length = FormatMessageW(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY | FORMAT_MESSAGE_ALLOCATE_BUFFER,
            format.c_str(), 0, 0, reinterpret_cast<wchar_t*>(&buffer), 0, reinterpret_cast<va_list*>(arguments));
        std::unique_ptr<wchar_t, decltype(&LocalFree)> storage(buffer, LocalFree);
        return length ? hstring(buffer, length) : text;
    }
}

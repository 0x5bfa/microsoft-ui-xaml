// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Slider/Slider.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/TickBar/TickBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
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
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void TickBar::paint(Surface& surface, Rect const& rect, double opacity)
    {
        Controls::Slider slider{ nullptr };
        for (auto parent = visual_parent(); parent && !slider; parent = node(parent).visual_parent())
            slider = parent.try_as<Controls::Slider>();
        if (!slider || !Fill()) return;
        auto frequency = slider.TickFrequency();
        auto range = slider.Maximum() - slider.Minimum();
        if (!(frequency > 0.) || !(range > 0.)) return;
        auto thumb = get_self<Controls::implementation::Slider>(slider)->thumb_length();
        bool vertical = slider.Orientation() == Controls::Orientation::Vertical;
        bool reversed = slider.IsDirectionReversed() != (vertical || slider.FlowDirection() == Xaml::FlowDirection::RightToLeft);
        double length = vertical ? rect.Height : rect.Width;
        double travel = std::max(0., length - thumb);
        double pixel = 1. / std::max(.01f, layoutScale);
        double start = std::max(0., (thumb - pixel) * .5);
        // Preserve the logical tick positions, skipping the smallest multiple that reaches 20 DIPs.
        double gap = std::max(1., travel * frequency / range);
        double stride = std::ceil(20. / gap);
        double count = std::min(std::floor(range / frequency / stride), std::floor(travel / (gap * stride)));
        for (double index = 0; index <= count; ++index)
        {
            auto offset = start + index * gap * stride;
            auto pos = static_cast<float>(std::round((reversed ? length - pixel - offset : offset) / pixel) * pixel);
            auto width = static_cast<float>(pixel);
            surface.fill(vertical ? Rect{ rect.X, rect.Y + pos, rect.Width, width } :
                Rect{ rect.X + pos, rect.Y, width, rect.Height }, Fill(), opacity);
        }
    }
}

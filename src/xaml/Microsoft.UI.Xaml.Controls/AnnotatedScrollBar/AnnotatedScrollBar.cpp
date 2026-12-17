// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnnotatedScrollBar/AnnotatedScrollBar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnnotatedScrollBar/AnnotatedScrollBarDetailLabelRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnnotatedScrollBar/AnnotatedScrollBarScrollingEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AnnotatedScrollBar::AnnotatedScrollBar()
    {
        initialize(LabelsDescriptor, single_threaded_observable_vector<Label>());
        observe();
    }

    void AnnotatedScrollBar::observe()
    {
        collectionChanged.revoke();
        if (auto observable = Labels().try_as<Collection>())
            collectionChanged = observable.VectorChanged(auto_revoke, [weak = get_weak()](auto&&, auto&&)
            {
                if (auto owner = weak.get())
                {
                    owner->dirty = true;
                    owner->InvalidateMeasure();
                }
            });
        dirty = true;
    }

    AnnotatedScrollBar::Visual AnnotatedScrollBar::default_content()
    {
        Controls::Grid root, labels;
        Controls::Border marker, preview;
        for (auto item : { marker, preview })
        {
            item.Width(4);
            item.Height(16);
            item.VerticalAlignment(Xaml::VerticalAlignment::Top);
            item.Background(Foreground());
        }
        preview.Opacity(.4);
        preview.Visibility(Xaml::Visibility::Collapsed);
        root.Children().Append(labels);
        root.Children().Append(marker);
        root.Children().Append(preview);
        track = root;
        labelsGrid = labels;
        thumb = marker;
        ghost = preview;
        return root;
    }

    void AnnotatedScrollBar::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"OnApplyTemplate");
        decrement.revoke();
        increment.revoke();
        if (Template())
        {
            track = GetTemplateChild(L"PART_VerticalGrid").try_as<Controls::Grid>();
            labelsGrid = GetTemplateChild(L"PART_LabelsGrid").try_as<Controls::Grid>();
            thumb = GetTemplateChild(L"PART_VerticalThumb").try_as<Element>();
            ghost = GetTemplateChild(L"PART_VerticalThumbGhost").try_as<Element>();
            detailPresenter = GetTemplateChild(L"PART_TooltipContentPresenter").try_as<Controls::ContentPresenter>();
            tip = GetTemplateChild(L"PART_DetailLabelToolTip").try_as<Controls::ToolTip>();
            auto hook = [&](hstring const& name, Kind kind, Primitives::ButtonBase::Click_revoker& token)
            {
                if (auto button = GetTemplateChild(name).try_as<Primitives::RepeatButton>())
                    token = button.Click(auto_revoke, [weak = get_weak(), kind](auto&&, auto&&)
                    {
                        if (auto owner = weak.get()) owner->move(owner->position, kind);
                    });
            };
            hook(L"PART_VerticalIncrementRepeatButton", Kind::IncrementButton, increment);
            hook(L"PART_VerticalDecrementRepeatButton", Kind::DecrementButton, decrement);
        }
        dirty = true;
        changedEvent(PanningInfo(), nullptr);
    }

    void AnnotatedScrollBar::replaced(Property const& key, Object const& old, Object const& value)
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"OnPropertyChanged", true, key.name);
        Control::replaced(key, old, value);
        if (&key == &LabelsDescriptor) observe();
        if (&key == &LabelTemplateDescriptor) dirty = true;
        if (&key == &IsEnabledDescriptor)
        {
            if (!IsEnabled()) { end_drag(); clear_detail(); }
            update_scrollable();
        }
    }

    static void populate(Controls::ContentPresenter const& item, Xaml::IElementFactory const& factory,
        winrt::Windows::Foundation::IInspectable const& value)
    {
        auto dataTemplate = factory.try_as<Xaml::DataTemplate>();
        auto selector = factory.try_as<Controls::DataTemplateSelector>();
        item.ContentTemplate(dataTemplate);
        item.ContentTemplateSelector(selector);
        if (factory && !dataTemplate && !selector)
        {
            Xaml::ElementFactoryGetArgs args;
            args.Data(value);
            args.Parent(item);
            item.Content(factory.GetElement(args));
        }
        else item.Content(value);
    }

    void AnnotatedScrollBar::rebuild()
    {
        auto grid = labelsGrid.get();
        if (!grid) return;
        dirty = false;
        heights.clear();
        grid.Children().Clear();
        auto values = Labels();
        if (!values) return;
        for (auto const& label : values)
        {
            Controls::ContentPresenter item;
            item.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
            item.VerticalAlignment(Xaml::VerticalAlignment::Top);
            populate(item, LabelTemplate(), LabelTemplate() ? label.as<Object>() : label.Content());
            item.Measure({ INFINITY, INFINITY });
            heights.push_back(item.DesiredSize().Height);
            grid.Children().Append(item);
        }
    }

    AnnotatedScrollBar::Size AnnotatedScrollBar::MeasureOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"MeasureOverride");
        if (dirty) rebuild();
        return Control::MeasureOverride(size);
    }

    AnnotatedScrollBar::Size AnnotatedScrollBar::ArrangeOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"ArrangeOverride", true);
        auto result = Control::ArrangeOverride(size);
        refresh_position();
        return result;
    }

    void AnnotatedScrollBar::refresh_position()
    {
        auto grid = labelsGrid.get();
        auto marker = thumb.get();
        if (!grid || !marker) return;
        auto length = std::max(0., grid.ActualHeight() - marker.ActualHeight());
        auto extent = maximum - minimum + viewport;
        factor = extent > 0 && length > 0 ? length / extent : 1.;
        if (sources) sources.InsertScalar(multiplier, float(-1. / factor));
        marker.Translation({ 0, float((position - minimum) * factor), 0 });
        layout_labels();
    }

    void AnnotatedScrollBar::layout_labels()
    {
        auto grid = labelsGrid.get();
        auto labels = Labels();
        if (dirty || !grid || !labels || !grid.ActualHeight() || labels.Size() != heights.size()) return;
        auto children = grid.Children();
        if (children.Size() != labels.Size()) return;
        double previousTop = -1;
        auto previous = children.Size();
        for (auto i = children.Size(); i-- > 0;)
        {
            auto current = children.GetAt(i).as<Element>();
            auto top = (labels.GetAt(i).ScrollOffset() - minimum) * factor;
            auto bottom = top + heights[i];
            current.Margin({ 0, top, 0, 0 });
            bool visible = top >= 0 && bottom <= grid.ActualHeight();
            if (visible && previousTop >= 0 && previousTop <= bottom)
            {
                // Preserve the last visible label, then prefer the first to intermediate labels.
                if (i == 0 && previous + 1 < children.Size())
                    children.GetAt(previous).Visibility(Xaml::Visibility::Collapsed);
                else visible = false;
            }
            current.Visibility(visible ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (visible) { previous = i; previousTop = top; }
        }
    }

    void AnnotatedScrollBar::SetPanningElementExpressionAnimationSources(
        UI::Composition::CompositionPropertySet const& values, hstring const& low, hstring const& high,
        hstring const& offset, hstring const& scale)
    {
        sources = values;
        multiplier = scale;
        auto marker = thumb.get();
        if (!marker) return;
        auto visual = node(marker).GetVisualInternal();
        visual.StopAnimation(L"Offset.Y");
        if (!values) return;
        values.InsertScalar(scale, float(-1. / factor));
        auto expression = values.Compositor().CreateExpressionAnimation(
            L"(Clamp(data." + offset + L", data." + low + L", data." + high + L") - data." + low + L") / -data." + scale);
        expression.SetReferenceParameter(L"data", values);
        visual.StartAnimation(L"Offset.Y", expression);
    }

    void AnnotatedScrollBar::move(double target, Kind kind)
    {
        if (!CanScroll()) return;
        bool relative = kind == Kind::IncrementButton || kind == Kind::DecrementButton;
        if (relative)
        {
            if (!SmallChange()) SmallChange(viewport / 8);
            target = position + (kind == Kind::IncrementButton ? -SmallChange() : SmallChange());
        }
        target = std::clamp(target, minimum, maximum);
        auto args = make<AnnotatedScrollBarScrollingEventArgs>(target, kind);
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::AnnotatedScrollBar,
            Controls::AnnotatedScrollBarScrollingEventArgs>>(L"Microsoft.UI.Xaml.Controls.AnnotatedScrollBar.Scrolling",
            self().as<Controls::AnnotatedScrollBar>(), args);
        if (!args.Cancel()) request(target, relative);
    }

    double AnnotatedScrollBar::coordinate(PointerArgs const& args)
    {
        auto grid = track.get();
        if (!grid) return 0;
        return std::clamp(double(args.GetCurrentPoint(grid).Position().Y), 0., grid.ActualHeight());
    }

    void AnnotatedScrollBar::detail(double top)
    {
        if (auto marker = ghost.get())
        {
            marker.Visibility(Xaml::Visibility::Visible);
            marker.Translation({ 0, float(top), 0 });
        }
        auto tooltip = tip.get();
        if (!has_handler(L"Microsoft.UI.Xaml.Controls.AnnotatedScrollBar.DetailLabelRequested")) return;
        auto args = make<AnnotatedScrollBarDetailLabelRequestedEventArgs>(std::min(minimum + top / factor, maximum + viewport));
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::AnnotatedScrollBar,
            Controls::AnnotatedScrollBarDetailLabelRequestedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.AnnotatedScrollBar.DetailLabelRequested", self().as<Controls::AnnotatedScrollBar>(), args);
        if (!tooltip) return;
        if (auto presenter = detailPresenter.get()) populate(presenter, DetailLabelTemplate(), args.Content());
        else tooltip.Content(args.Content());
        tooltip.VerticalOffset(top);
        tooltip.IsOpen(!!args.Content());
    }

    void AnnotatedScrollBar::clear_detail()
    {
        if (auto marker = ghost.get()) marker.Visibility(Xaml::Visibility::Collapsed);
        if (auto tooltip = tip.get()) tooltip.IsOpen(false);
    }

    void AnnotatedScrollBar::OnPointerEntered(PointerArgs const& args) { if (IsEnabled()) detail(coordinate(args)); }
    void AnnotatedScrollBar::OnPointerExited(PointerArgs const&) { if (!pointer) clear_detail(); }

    void AnnotatedScrollBar::OnPointerPressed(PointerArgs const& args)
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"OnPointerPressed");
        if (!CanScroll() || pointer || !track.get()) return;
        auto point = args.GetCurrentPoint(nullptr);
        bool mouse = args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Mouse;
        if (mouse && !point.Properties().IsLeftButtonPressed()) return;
        move(minimum + coordinate(args) / factor, Kind::Click);
        if (!mouse)
        {
            PanArgs requestArgs(point);
            panEvent(PanningInfo(), requestArgs);
            if (requestArgs.Handled()) { args.Handled(true); return; }
        }
        if (CapturePointer(args.Pointer()))
        {
            pointer = args.Pointer().PointerId();
            drag(mouse);
            args.Handled(true);
        }
    }

    void AnnotatedScrollBar::OnPointerMoved(PointerArgs const& args)
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"OnPointerMoved", true);
        if (!IsEnabled() || (pointer && *pointer != args.Pointer().PointerId())) return;
        auto top = coordinate(args);
        detail(top);
        if (pointer) move(minimum + top / factor, Kind::Drag);
    }

    void AnnotatedScrollBar::end_drag()
    {
        if (!pointer) return;
        pointer.reset();
        drag(false);
        ReleasePointerCaptures();
    }

    void AnnotatedScrollBar::OnPointerReleased(PointerArgs const& args)
    {
        mux::runtime::trace_control(*this, L"AnnotatedScrollBar", L"OnPointerReleased");
        if (pointer && *pointer == args.Pointer().PointerId()) { end_drag(); args.Handled(true); }
    }

    void AnnotatedScrollBar::OnPointerCaptureLost(PointerArgs const&) { end_drag(); clear_detail(); }
    void AnnotatedScrollBar::OnPointerCanceled(PointerArgs const&) { end_drag(); clear_detail(); }

    weak_ref<AnnotatedScrollBar> AnnotatedScrollBar::get_weak() { return public_weak<AnnotatedScrollBar>(); }

    hstring AnnotatedScrollBar::GetRuntimeClassName() const { return L"Microsoft.UI.Xaml.Controls.AnnotatedScrollBar"; }

    AnnotatedScrollBar::Controller AnnotatedScrollBar::ScrollController() { return get_strong().as<Controller>(); }

    bool AnnotatedScrollBar::controller_enabled() { return IsEnabled(); }

    AnnotatedScrollBar::Panning AnnotatedScrollBar::PanningInfo() { return get_strong().as<Panning>(); }

    bool AnnotatedScrollBar::IsRailEnabled() { return true; }

    Controls::Orientation AnnotatedScrollBar::PanOrientation() { return Controls::Orientation::Vertical; }

    AnnotatedScrollBar::Visual AnnotatedScrollBar::PanningElementAncestor() { return track.get(); }

    event_token AnnotatedScrollBar::Changed(ChangedHandler const& handler) { return changedEvent.add(handler); }

    void AnnotatedScrollBar::Changed(event_token const& token) noexcept { changedEvent.remove(token); }

    event_token AnnotatedScrollBar::PanRequested(PanHandler const& handler) { return panEvent.add(handler); }

    void AnnotatedScrollBar::PanRequested(event_token const& token) noexcept { panEvent.remove(token); }
}

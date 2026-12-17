// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBadge/InfoBadge.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void InfoBadge::UpdateDefaultBrushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"InfoBadgeForeground", { 255, 255, 255, 255 }, { 255, 0, 0, 0 });
        brushes.set(BackgroundDescriptor, L"InfoBadgeBackground", { 255, 0, 103, 192 }, { 255, 96, 205, 255 });
    }

    InfoBadge::InfoBadge()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InfoBadge>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, Controls::InfoBadgeTemplateSettings{});
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(MinHeightDescriptor, box_value(4.));
        initialize(MinWidthDescriptor, box_value(4.));
        initialize(MaxHeightDescriptor, box_value(16.));
        SizeChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto badge = weak.get()) badge->UpdateCornerRadius();
        });
    }

    InfoBadge::Visual InfoBadge::default_content()
    {
        UpdateDefaultBrushes();
        Controls::Grid grid;
        grid.Name(L"RootGrid");
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        template_binding(grid, Controls::Grid::PaddingProperty(), PaddingProperty());
        Controls::TextBlock text;
        text.Name(L"ValueTextBlock");
        text.FontSize(11);
        text.Margin({ 4, 0, 4, 2 });
        text.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(text, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
        grid.Children().Append(text);
        Controls::Border presenter;
        presenter.Name(L"IconPresenter");
        presenter.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        grid.Children().Append(presenter);
        return grid;
    }

    void InfoBadge::OnApplyTemplate()
    {
        UpdateDisplayKind();
        UpdateCornerRadius();
    }

    InfoBadge::Size InfoBadge::MeasureOverride(Size const& availableSize)
    {
        auto size = Control::MeasureOverride(availableSize);
        size.Width = std::max(size.Width, size.Height);
        return size;
    }

    void InfoBadge::replacing(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &ValueDescriptor && unbox_value<int32_t>(next) < -1)
            throw hresult_out_of_bounds(L"Value must be equal to or greater than -1");
        Control::replacing(key, old, next);
    }

    void InfoBadge::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ActualThemeDescriptor && applied && !Template()) UpdateDefaultBrushes();
        if (&key == &ValueDescriptor || &key == &IconSourceDescriptor) UpdateDisplayKind();
        if (&key == &CornerRadiusDescriptor) UpdateCornerRadius();
    }

    void InfoBadge::UpdateDisplayKind()
    {
        auto value = Value();
        auto source = IconSource();
        auto icon = value < 0 && source ? source.CreateIconElement() : nullptr;
        bool font = source && source.try_as<Controls::FontIconSource>();
        TemplateSettings().IconElement(icon);
        go_to_state(value >= 0 ? L"Value" : !source ? L"Dot" : font ? L"FontIcon" : L"Icon", true);
        if (applied && !Template())
        {
            auto text = GetTemplateChild(L"ValueTextBlock").as<Controls::TextBlock>();
            text.Text(value >= 0 ? to_hstring(value) : hstring{});
            text.Visibility(value >= 0 ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            auto presenter = GetTemplateChild(L"IconPresenter").as<Controls::Border>();
            presenter.Child(icon);
            presenter.Margin(font ? Xaml::Thickness{ 4, 0, 4, 2 } : Xaml::Thickness{ 4, 4, 4, 4 });
            presenter.Visibility(icon ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
    }

    void InfoBadge::UpdateCornerRadius()
    {
        auto radius = ActualHeight() * .5;
        auto corners = ReadLocalValue(CornerRadiusProperty()) == Xaml::DependencyProperty::UnsetValue() ?
            Xaml::CornerRadius{ radius, radius, radius, radius } : CornerRadius();
        TemplateSettings().InfoBadgeCornerRadius(corners);
        if (!Template())
            if (auto grid = visual.get().try_as<Controls::Grid>()) grid.CornerRadius(corners);
    }

    int32_t InfoBadge::DefaultValue() { return -1; }

    Xaml::Thickness InfoBadge::inset() { return {}; }

    void InfoBadge::paint(Surface& surface, Rect const& area, double opacity)
    {
        if (!visual.get()) Control::paint(surface, area, opacity);
    }
}

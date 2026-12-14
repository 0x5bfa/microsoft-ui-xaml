// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::text_entry
{
    // Keep header and description outside the editable surface. The same part names are
    // used by the stock text controls and by templates supplied by applications.
    inline Controls::StackPanel layout(Xaml::UIElement const& face)
    {
        Controls::StackPanel root;
        get_self<Xaml::implementation::FrameworkElement>(root.as<Xaml::FrameworkElement>())->scopeRoot = true;
        Controls::ContentPresenter header;
        header.Name(L"HeaderContentPresenter");
        root.Children().Append(header);
        Controls::StackPanel body;
        body.Children().Append(face);
        Controls::ContentPresenter description;
        description.Name(L"DescriptionPresenter");
        body.Children().Append(description);
        root.Children().Append(body);
        return root;
    }

    inline void labels(Control& owner, mux::runtime::Object const& heading, Xaml::DataTemplate const& blueprint,
        mux::runtime::Object const& description)
    {
        if (auto part = owner.GetTemplateChild(L"HeaderContentPresenter").try_as<Controls::ContentPresenter>())
        {
            if (part.ContentTemplate() != blueprint) part.ContentTemplate(blueprint);
            if (part.Content() != heading) part.Content(heading);
            part.Visibility(heading || blueprint ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (auto part = owner.GetTemplateChild(L"DescriptionPresenter").try_as<Controls::ContentPresenter>())
        {
            if (part.Content() != description) part.Content(description);
            part.Visibility(description ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
    }

    inline bool focus_moved_within(Control& owner, Xaml::RoutedEventArgs const& args,
        Xaml::UIElement const& companion = nullptr)
    {
        auto host = owner.host();
        auto target = host ? host->focused.get() : nullptr;
        // An island losing keyboard focus retains its logical target. Only a move to
        // a different part of the control should preserve the active editing session.
        if (!target || target == args.OriginalSource()) return false;
        auto control = owner.self();
        for (; target; target = Control::node(target).visual_parent())
            if (target == control || target == companion) return true;
        return false;
    }

    inline void editor_style(Control& owner, Controls::TextBox const& input)
    {
        input.IsEnabled(owner.IsEnabled());
        input.FlowDirection(owner.FlowDirection());
        input.Language(owner.Language());
        if (owner.Template()) return;
        auto forward = [&](Xaml::DependencyProperty const& key)
        {
            auto source = owner.ReadLocalValue(key);
            if (source != Xaml::DependencyProperty::UnsetValue()) input.SetValue(key, source);
            else input.ClearValue(key);
        };
        forward(Controls::Control::BackgroundProperty());
        forward(Controls::Control::BorderBrushProperty());
        forward(Controls::Control::BorderThicknessProperty());
        forward(Controls::Control::CornerRadiusProperty());
        forward(Controls::Control::PaddingProperty());
        forward(Controls::Control::FontSizeProperty());
        forward(Controls::Control::FontWeightProperty());
        forward(Controls::Control::FontStyleProperty());
        forward(Controls::Control::FontFamilyProperty());
        forward(Controls::Control::ForegroundProperty());
    }

    inline void text(Controls::TextBox const& input, hstring const& value, bool atEnd = false)
    {
        if (input.Text() != value) input.Text(value);
        if (atEnd) input.Select(int32_t(value.size()), 0);
    }

    struct Guard
    {
        explicit Guard(bool& value) : flag(value), previous(std::exchange(flag, true)) {}
        ~Guard() { flag = previous; }
        bool& flag;
        bool previous;
    };
}

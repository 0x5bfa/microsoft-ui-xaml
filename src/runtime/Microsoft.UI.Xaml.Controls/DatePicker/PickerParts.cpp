// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerParts.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::picking
{
    Controls::StackPanel Parts::build(Names const& fields)
    {
        Controls::StackPanel root, line;
        get_self<Xaml::implementation::FrameworkElement>(root.as<Xaml::FrameworkElement>())->scopeRoot = true;
        layout = root;
        Controls::ContentPresenter headerPart;
        headerPart.Name(L"HeaderContentPresenter");
        root.Children().Append(headerPart);
        Controls::Button trigger;
        trigger.Name(L"FlyoutButton");
        trigger.HorizontalAlignment(Xaml::HorizontalAlignment::Stretch);
        line.Orientation(Controls::Orientation::Horizontal);
        for (int i = 0; i < 3; ++i)
        {
            Controls::TextBlock label;
            label.Name(hstring(fields[i]) + L"TextBlock");
            label.Margin({ 8, 4, 8, 4 });
            line.Children().Append(label);
            text[i] = label;
        }
        row = line;
        trigger.Content(line);
        root.Children().Append(trigger);
        return root;
    }

    void Parts::attach(Controls::Control const& control, Names const& fields,
        std::function<void()> const& open, std::function<void(int, int)> const& select)
    {
        auto owner = get_self<Control>(control);
        presenter = owner->GetTemplateChild(L"HeaderContentPresenter").try_as<Controls::ContentPresenter>();
        if (auto trigger = owner->GetTemplateChild(L"FlyoutButton").try_as<Primitives::ButtonBase>())
        {
            button = trigger;
            click = trigger.Click([open](auto const&, auto const&) { open(); });
        }
        for (int i = 0; i < 3; ++i)
        {
            auto name = hstring(fields[i]);
            if (auto label = owner->GetTemplateChild(name + L"TextBlock").try_as<Controls::TextBlock>()) text[i] = label;
            auto part = owner->GetTemplateChild(name + L"Picker");
            if (auto wheel = part.try_as<Primitives::LoopingSelector>())
            {
                wheels[i] = wheel;
                subscriptions[i] = wheel.SelectionChanged([i, select](auto const& sender, auto const&)
                {
                    select(i, sender.template as<Primitives::LoopingSelector>().SelectedIndex());
                });
            }
            else if (auto list = part.try_as<Primitives::Selector>())
            {
                selectors[i] = list;
                subscriptions[i] = list.SelectionChanged([i, select](auto const& sender, auto const&)
                {
                    select(i, sender.template as<Primitives::Selector>().SelectedIndex());
                });
            }
        }
    }

    void Parts::detach()
    {
        if (auto trigger = button.get()) trigger.Click(click);
        for (int i = 0; i < 3; ++i)
        {
            if (auto wheel = wheels[i].get()) wheel.SelectionChanged(subscriptions[i]);
            if (auto list = selectors[i].get()) list.SelectionChanged(subscriptions[i]);
        }
        *this = {};
    }

    void Parts::header(Object const& value, Xaml::DataTemplate const& blueprint, bool left)
    {
        if (auto root = layout.get()) root.Orientation(left ? Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
        if (auto part = presenter.get())
        {
            part.ContentTemplate(blueprint);
            part.Content(value);
            part.Visibility(value || blueprint ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
    }

    void Parts::display(hstring const& pattern, Names const& tokens, Labels const& labels,
        std::array<bool, 3> const& visible, Controls::Orientation direction, bool selected)
    {
        std::wstring_view order{ pattern };
        std::array<int, 3> indices{ 0, 1, 2 };
        std::stable_sort(indices.begin(), indices.end(), [&](int a, int b)
        {
            return order.find(tokens[a]) < order.find(tokens[b]);
        });
        auto line = row.get();
        if (line) line.Orientation(direction);
        hstring description;
        int column = 0;
        for (int i : indices)
        {
            auto visibility = visible[i] ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
            if (auto label = text[i].get())
            {
                label.Text(labels[i]);
                label.Visibility(visibility);
                if (line)
                {
                    auto children = line.Children();
                    if (children.GetAt(column) != label)
                    {
                        uint32_t index{};
                        if (children.IndexOf(label, index)) children.RemoveAt(index);
                        children.InsertAt(column, label);
                    }
                }
                else if (visible[i]) Controls::Grid::SetColumn(label, column * 2);
            }
            if (auto list = selectors[i].get()) list.Visibility(visibility);
            if (auto wheel = wheels[i].get()) wheel.Visibility(visibility);
            if (visible[i])
            {
                if (!description.empty()) description = description + L" ";
                description = description + labels[i];
            }
            if (visible[i] || line) ++column;
        }
        if (auto trigger = button.get())
        {
            Automation::AutomationProperties::SetName(trigger, description);
            if (line) line.Opacity(selected ? 1.0 : 0.65);
        }
    }

    bool Parts::has_selector(int field) const { return wheels[field].get() || selectors[field].get(); }

    void Parts::options(int field, Values values, int index)
    {
        filling = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ filling };
        auto source = single_threaded_vector<Object>(std::move(values));
        if (auto wheel = wheels[field].get())
        {
            wheel.Items(source);
            wheel.SelectedIndex(index);
        }
        if (auto list = selectors[field].get())
        {
            list.ItemsSource(source);
            list.SelectedIndex(index);
        }
    }

    bool Parts::shortcut(Input::KeyRoutedEventArgs const& args) const
    {
        using Key = winrt::Windows::System::VirtualKey;
        return button.get() && (args.Key() == Key::Up || args.Key() == Key::Down) && args.KeyStatus().IsMenuKeyDown;
    }
}

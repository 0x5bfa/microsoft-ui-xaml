// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void PickerFlyoutBase::complete(Object const& value)
    {
        if (auto request = std::exchange(pending, nullptr))
        {
            request->result = value;
            request->ready = true;
            if (request->resume) request->resume();
        }
    }

    void PickerFlyoutBase::dismissed() { complete(nullptr); }

    bool PickerFlyoutBase::confirm()
    {
        if (!IsOpen() || confirming) return false;
        confirming = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ confirming };
        get_strong().as<Primitives::IPickerFlyoutBaseOverrides>().OnConfirmed();
        return true;
    }

    Controls::Button PickerFlyoutBase::action(hstring const& label, std::function<void(PickerFlyoutBase&)> invoke)
    {
        Controls::TextBlock text;
        text.Text(label);
        Controls::Button button;
        button.Content(text);
        button.Click([weak = get_weak(), invoke = std::move(invoke)](auto const&, auto const&)
        {
            if (auto owner = weak.get()) invoke(*owner.get());
        });
        return button;
    }

    Controls::Control PickerFlyoutBase::present(Xaml::UIElement const& content, bool buttons)
    {
        auto view = make<Controls::implementation::PickerFlyoutPresenter>();
        Controls::StackPanel panel;
        panel.Background(Media::SolidColorBrush({ 255, 255, 255, 255 }));
        panel.Padding({ 8, 8, 8, 8 });
        panel.Spacing(4);
        auto title = GetTitle(get_strong().as<Xaml::DependencyObject>());
        if (!title.empty())
        {
            Controls::TextBlock header;
            header.Text(title);
            panel.Children().Append(header);
        }
        if (content) panel.Children().Append(content);
        if (buttons)
        {
            Controls::StackPanel row;
            row.Orientation(Controls::Orientation::Horizontal);
            row.Children().Append(action(L"\u2713", [](auto& owner) { owner.confirm(); }));
            row.Children().Append(action(L"\u00d7", [](auto& owner) { owner.Hide(); }));
            panel.Children().Append(row);
        }
        view.Content(panel);
        return view;
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void PickerFlyout::OnConfirmed()
    {
        complete(box_value(true));
        using Args = Controls::PickerConfirmedEventArgs;
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::PickerFlyout, Args>>(
            L"Microsoft.UI.Xaml.Controls.PickerFlyout.Confirmed", get_strong().as<Controls::PickerFlyout>(), Args{});
        Hide();
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PickerFlyout/PickerFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/PickerFlyoutBase/PickerFlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PickerFlyoutPresenter/PickerFlyoutPresenter.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void PickerFlyoutBase::validate_show(Xaml::FrameworkElement const& target)
    {
        using mux::runtime::localized_string;
        using mux::runtime::StringTable;
        tracking.check_thread();
        if (!target) throw hresult_invalid_argument();
        // Report start failures synchronously, before creating the async operation.
        if (pending) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED, localized_string(5530,
            L"Only a single async operation can be in progress for a given flyout instance.", StringTable::Phone));
        if (IsOpen()) throw hresult_error(E_ASYNC_OPERATION_NOT_STARTED, localized_string(5533,
            L"Async operation cannot be started on a flyout that is already open.", StringTable::Phone));
    }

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
        view.Content(panel_for(content, buttons));
        return view;
    }

    Controls::StackPanel PickerFlyoutBase::field(weak_ref<Controls::TextBlock>& label, hstring const& name,
        std::function<void(PickerFlyoutBase&, int)> change)
    {
        Controls::StackPanel column;
        Controls::TextBlock text;
        label = text;
        Automation::AutomationProperties::SetName(column, name);
        column.Children().Append(action(L"+", [change](auto& owner) { change(owner, 1); }));
        column.Children().Append(text);
        column.Children().Append(action(L"\u2212", [change](auto& owner) { change(owner, -1); }));
        return column;
    }

    Controls::StackPanel PickerFlyoutBase::panel_for(Xaml::UIElement const& content, bool buttons, bool dateTime)
    {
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
            using mux::runtime::localized_string;
            using mux::runtime::StringTable;
            auto done = localized_string(5130, L"Done", StringTable::Phone);
            auto cancel = localized_string(5131, L"Cancel", StringTable::Phone);
            auto accept = action(dateTime ? hstring(L"\u2713") : done, [](auto& owner) { owner.confirm(); });
            auto dismiss = action(dateTime ? hstring(L"\u00d7") : cancel, [](auto& owner) { owner.Hide(); });
            Automation::AutomationProperties::SetName(accept, dateTime ?
                localized_string(5602, L"Accept", StringTable::Phone) : done);
            Automation::AutomationProperties::SetName(dismiss, dateTime ?
                localized_string(5603, L"Dismiss", StringTable::Phone) : cancel);
            row.Children().Append(accept);
            row.Children().Append(dismiss);
            panel.Children().Append(row);
        }
        return panel;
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

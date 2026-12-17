// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NumberBox/NumberBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NumberBox/NumberBoxExpression.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NumberBox/NumberBoxValueChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/NumberBoxAutomationPeer/NumberBoxAutomationPeer.h"
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.System.UserProfile.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace formatting = winrt::Windows::Globalization::NumberFormatting;
    using mux::runtime::Key;

    namespace
    {
        formatting::DecimalFormatter regional_formatter()
        {
            formatting::DecimalFormatter result{ nullptr };
            wchar_t locale[LOCALE_NAME_MAX_LENGTH]{};
            if (GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH))
            {
                if (auto sort = wcschr(locale, L'_')) *sort = L'\0';
                if (winrt::Windows::Globalization::Language::IsWellFormed(locale))
                {
                    std::vector<hstring> languages{ hstring(locale) };
                    result = formatting::DecimalFormatter(languages,
                        winrt::Windows::System::UserProfile::GlobalizationPreferences::HomeGeographicRegion());
                }
            }
            if (!result) result = formatting::DecimalFormatter{};
            result.IntegerDigits(1);
            result.FractionDigits(0);
            return result;
        }

        Controls::Primitives::RepeatButton spin_button(bool up, bool popup)
        {
            Controls::Primitives::RepeatButton button;
            button.Name(popup ? (up ? L"PopupUpSpinButton" : L"PopupDownSpinButton") :
                (up ? L"UpSpinButton" : L"DownSpinButton"));
            button.Content(box_value(hstring(up ? L"\x2303" : L"\x2304")));
            button.IsTabStop(false);
            button.Width(32);
            Automation::AutomationProperties::SetName(button, up ? L"Increment" : L"Decrement");
            return button;
        }
    }

    NumberBox::Object NumberBox::initial(Property const& key)
    {
        if (&key == &NumberFormatterDescriptor)
        {
            if (!defaultFormatter.get()) defaultFormatter.set(regional_formatter().as<Formatter>());
            return defaultFormatter.get();
        }
#ifdef MUX_PRERELEASE
        if (&key == &InputScopeDescriptor)
        {
            if (!scope.get())
            {
                Input::InputScope value;
                value.Names().Append(Input::InputScopeName(Input::InputScopeNameValue::Number));
                scope.set(value);
            }
            return scope.get();
        }
#endif
        return Control::initial(key);
    }

    void NumberBox::ValidateNumberFormatter(Formatter const& value)
    {
        if (!value.try_as<formatting::INumberParser>())
            throw hresult_invalid_argument(L"NumberFormatter must implement both INumberFormatter2 and INumberParser.");
    }

    NumberBox::Peer NumberBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::NumberBoxAutomationPeer(self().as<Controls::NumberBox>());
    }

    void NumberBox::coerce()
    {
        auto current = Value();
        if (!std::isnan(current) && ValidationMode() == Controls::NumberBoxValidationMode::InvalidInputOverwritten)
        {
            if (current > Maximum()) update(ValueDescriptor, Source::Local, box_value(Maximum()));
            else if (current < Minimum()) update(ValueDescriptor, Source::Local, box_value(Minimum()));
        }
    }

    void NumberBox::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) detach();
        Control::replaced(key, old, next);
        if (&key == &ValueDescriptor)
        {
            if (changingValue) return;
            text_entry::Guard guard(changingValue);
            auto previous = unbox_value<double>(old);
            coerce();
            auto current = Value();
            if (previous != current && !(std::isnan(previous) && std::isnan(current)))
            {
                raise<winrt::Windows::Foundation::TypedEventHandler<Controls::NumberBox, Controls::NumberBoxValueChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.NumberBox.ValueChanged", self().as<Controls::NumberBox>(),
                    make<NumberBoxValueChangedEventArgs>(previous, current));
                if (auto active = peer.get())
                    active.RaisePropertyChangedEvent(Automation::RangeValuePatternIdentifiers::ValueProperty(), old, box_value(current));
            }
            format();
            update_state(false);
            return;
        }
        if (&key == &MinimumDescriptor || &key == &MaximumDescriptor)
        {
            if (Minimum() > Maximum())
            {
                if (&key == &MinimumDescriptor) Maximum(Minimum());
                else Minimum(Maximum());
            }
            coerce();
            accessibility();
        }
        else if (&key == &TextDescriptor)
        {
            if (!changingText)
                if (auto input = editor.get())
                {
                    text_entry::text(input, Text());
                    validate();
                }
            return;
        }
        else if (&key == &NumberFormatterDescriptor) format();
        else if (&key == &ValidationModeDescriptor) { validate(); coerce(); }
        else if (&key == &SpinButtonPlacementModeDescriptor) show_spin(focused);
        else if (&key != &IsWrapEnabledDescriptor && &key != &SmallChangeDescriptor) sync_editor();
        update_state(false);
    }

    void NumberBox::format()
    {
        if (auto input = editor.get())
        {
            hstring text;
            if (!std::isnan(Value()))
            {
                formatting::SignificantDigitsNumberRounder rounder;
                rounder.SignificantDigits(10);
                text = NumberFormatter().FormatDouble(rounder.RoundDouble(Value()));
            }
            text_entry::Guard guard(changingText);
            text_entry::text(input, text);
            update(TextDescriptor, Source::Local, box_value(text));
        }
    }

    void NumberBox::validate()
    {
        auto input = editor.get();
        if (!input || changingText) return;
        auto source = input.Text();
        auto text = std::wstring_view(source);
        constexpr std::wstring_view spaces{ L" \n\r\t\f\v" };
        auto first = text.find_first_not_of(spaces);
        if (first == text.npos)
        {
            update(ValueDescriptor, Source::Local, box_value(DefaultValue()));
            return;
        }
        text = text.substr(first, text.find_last_not_of(spaces) - first + 1);
        auto parser = NumberFormatter().as<formatting::INumberParser>();
        auto parsed = AcceptsExpression() ? mux::runtime::numbers::Expression::Compute(text, parser) :
            parser.ParseDouble(hstring(text));
        if (!parsed)
        {
            if (ValidationMode() == Controls::NumberBoxValidationMode::InvalidInputOverwritten) format();
        }
        else if (parsed.Value() == Value() || (std::isnan(parsed.Value()) && std::isnan(Value()))) format();
        else update(ValueDescriptor, Source::Local, box_value(parsed.Value()));
    }

    void NumberBox::step(double change)
    {
        validate();
        if (std::isnan(Value())) return;
        auto next = Value() + change;
        if (IsWrapEnabled())
        {
            if (next > Maximum()) next = Minimum();
            else if (next < Minimum()) next = Maximum();
        }
        update(ValueDescriptor, Source::Local, box_value(next));
        if (auto input = editor.get()) input.Select(int32_t(input.Text().size()), 0);
    }

    NumberBox::Visual NumberBox::default_content()
    {
        Controls::Grid face;
        Controls::TextBox input;
        input.Name(L"InputBox");
        face.Children().Append(input);
        Controls::StackPanel buttonsPanel;
        buttonsPanel.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        buttonsPanel.Orientation(Controls::Orientation::Horizontal);
        buttonsPanel.Children().Append(spin_button(true, false));
        buttonsPanel.Children().Append(spin_button(false, false));
        face.Children().Append(buttonsPanel);
        return text_entry::layout(face);
    }

    void NumberBox::wire(Button const& button, bool up)
    {
        if (!button) return;
        auto token = button.Click([weak = get_weak(), up](auto const&, auto const&)
        {
            if (auto owner = weak.get())
                owner->step(up ? owner->SmallChange() : -owner->SmallChange());
        });
        buttons.emplace_back(make_weak(button), token);
    }

    void NumberBox::detach()
    {
        show_spin(false);
        if (auto input = editor.get(); input && preview) input.PreviewKeyDown(preview);
        for (auto& [part, token] : buttons) if (auto button = part.get()) button.Click(token);
        buttons.clear();
        editor = {};
        popup = {};
        flyout.set(nullptr);
        preview = {};
    }

    void NumberBox::OnApplyTemplate()
    {
        detach();
        editor = GetTemplateChild(L"InputBox").try_as<Controls::TextBox>();
        popup = GetTemplateChild(L"UpDownPopup").try_as<Primitives::Popup>();
        wire(GetTemplateChild(L"UpSpinButton").try_as<Button>(), true);
        wire(GetTemplateChild(L"DownSpinButton").try_as<Button>(), false);
        if (popup.get())
        {
            wire(GetTemplateChild(L"PopupUpSpinButton").try_as<Button>(), true);
            wire(GetTemplateChild(L"PopupDownSpinButton").try_as<Button>(), false);
        }
        if (auto input = editor.get())
        {
            preview = input.PreviewKeyDown([weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
            {
                if (auto owner = weak.get()) owner->OnKeyDown(args);
            });
            sync_editor();
            if (ReadLocalValue(ValueProperty()) == Xaml::DependencyProperty::UnsetValue() &&
                ReadLocalValue(TextProperty()) != Xaml::DependencyProperty::UnsetValue())
            {
                text_entry::text(input, Text());
                validate();
            }
            else format();
        }
        update_state(false);
    }

    void NumberBox::accessibility()
    {
        auto input = editor.get();
        if (!input) return;
        using AP = Automation::AutomationProperties;
        auto name = AP::GetName(self());
        if (name.empty()) name = unbox_value_or<hstring>(Header(), hstring{});
        if (!name.empty())
        {
            if (Minimum() != DefaultMinimum()) name = name + L" Minimum " + to_hstring(Minimum());
            if (Maximum() != DefaultMaximum()) name = name + L" Maximum " + to_hstring(Maximum());
        }
        AP::SetName(input, name);
        AP::SetLabeledBy(input, AP::GetLabeledBy(self()));
    }

    void NumberBox::sync_editor()
    {
        auto input = editor.get();
        if (!input) return;
        text_entry::editor_style(*this, input);
        input.PlaceholderText(PlaceholderText());
        input.SelectionFlyout(SelectionFlyout());
        input.SelectionHighlightColor(SelectionHighlightColor());
        input.TextReadingOrder(TextReadingOrder());
        input.PreventKeyboardDisplayOnProgrammaticFocus(PreventKeyboardDisplayOnProgrammaticFocus());
        input.IsSpellCheckEnabled(false);
        input.IsTextPredictionEnabled(false);
#ifdef MUX_PRERELEASE
        input.InputScope(InputScope());
        input.TextAlignment(TextAlignment());
#endif
        text_entry::labels(*this, Header(), HeaderTemplate(), Description());
        accessibility();
    }

    void NumberBox::update_state(bool transitions)
    {
        if (!applied) return;
        auto mode = SpinButtonPlacementMode();
        auto state = mode == Placement::Inline ? L"SpinButtonsVisible" :
            mode == Placement::Compact ? L"SpinButtonsPopup" : L"SpinButtonsCollapsed";
        bool unbounded = IsWrapEnabled() || ValidationMode() != Controls::NumberBoxValidationMode::InvalidInputOverwritten;
        bool up = !std::isnan(Value()) && (unbounded || Value() < Maximum());
        bool down = !std::isnan(Value()) && (unbounded || Value() > Minimum());
        go_to_state(IsEnabled() ? L"Normal" : L"Disabled", transitions);
        go_to_state(state, transitions);
        go_to_state(up ? L"UpSpinButtonEnabled" : L"UpSpinButtonDisabled", transitions);
        go_to_state(down ? L"DownSpinButtonEnabled" : L"DownSpinButtonDisabled", transitions);
        if (auto input = editor.get())
        {
            get_self<Control>(input.as<Controls::Control>())->go_to_state(state, transitions);
            if (!Template()) input.Margin({ 0, 0, mode == Placement::Inline ? 64. : 0., 0 });
        }
        for (auto const& entry : buttons)
            if (auto button = entry.first.get())
            {
                auto name = button.Name();
                auto increase = name == L"UpSpinButton" || name == L"PopupUpSpinButton";
                button.IsEnabled(IsEnabled() && (increase ? up : down));
                if (name == L"UpSpinButton" || name == L"DownSpinButton")
                    button.Visibility(mode == Placement::Inline ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            }
    }

    void NumberBox::show_spin(bool open)
    {
        open = open && IsEnabled() && SpinButtonPlacementMode() == Placement::Compact && XamlRoot();
        if (auto part = popup.get()) { part.IsOpen(open); return; }
        auto drop = flyout.get();
        if (!open) { if (drop) drop.Hide(); return; }
        if (!drop)
        {
            Controls::StackPanel panel;
            for (auto increase : { true, false })
            {
                auto part = spin_button(increase, true);
                wire(part, increase);
                panel.Children().Append(part);
            }
            drop = Controls::Flyout{};
            drop.Content(panel);
            drop.Placement(Primitives::FlyoutPlacementMode::Right);
            flyout.set(drop);
            update_state(false);
        }
        if (!drop.IsOpen()) drop.ShowAt(element());
    }

    void NumberBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        if (focused) return;
        focused = true;
        if (auto input = editor.get())
        {
            if (args.OriginalSource() == self()) input.Focus(Xaml::FocusState::Programmatic);
            input.SelectAll();
        }
        show_spin(true);
    }

    void NumberBox::OnLostFocus(Xaml::RoutedEventArgs const& args)
    {
        if (text_entry::focus_moved_within(*this, args)) return;
        focused = false;
        validate();
        show_spin(false);
    }

    void NumberBox::changing_root(bool live)
    {
        if (!live) { focused = false; show_spin(false); }
        Control::changing_root(live);
    }

    void NumberBox::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        switch (args.OriginalKey())
        {
        case Key::Up: step(SmallChange()); break;
        case Key::Down: step(-SmallChange()); break;
        case Key::PageUp: step(LargeChange()); break;
        case Key::PageDown: step(-LargeChange()); break;
        default: return;
        }
        args.Handled(true);
    }

    void NumberBox::OnKeyUp(Input::KeyRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        switch (args.OriginalKey())
        {
        case Key::Enter: case Key::GamepadA: validate(); break;
        case Key::Escape: case Key::GamepadB: format(); break;
        default: return;
        }
        args.Handled(true);
    }

    void NumberBox::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if (!IsEnabled() || !focused || args.Handled()) return;
        auto delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (delta) step(delta > 0 ? SmallChange() : -SmallChange());
        args.Handled(true);
    }

    double NumberBox::DefaultMinimum() { return -std::numeric_limits<double>::max(); }

    double NumberBox::DefaultMaximum() { return std::numeric_limits<double>::max(); }

    double NumberBox::DefaultValue() { return std::numeric_limits<double>::quiet_NaN(); }

    double NumberBox::DefaultSmallChange() { return 1; }

    double NumberBox::DefaultLargeChange() { return 10; }

    Xaml::TextAlignment NumberBox::DefaultTextAlignment() { return Xaml::TextAlignment::Left; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_NUMBERBOX
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/NumberBoxAutomationPeer/NumberBoxAutomationPeer.cpp"
#undef WINUI_XAML_NUMBERBOX
}

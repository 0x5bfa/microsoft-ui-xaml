// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationCommand.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::validation
{
    using Presenter = Controls::ContentPresenter;
    using Element = Xaml::FrameworkElement;
    using Framework = Xaml::implementation::FrameworkElement;

    static Object member(Control& owner, std::wstring_view name)
    {
        auto key = mux::runtime::find_property(owner.self(), name);
        return key ? owner.GetValue(key) : nullptr;
    }

    // Looking up a deferred template child by name realizes it. When clearing
    // an error, search only the existing tree and respect nested name scopes.
    static Presenter existing(Framework& root, hstring const& name)
    {
        for (auto const& child : root.children())
        {
            auto element = child.try_as<Element>();
            if (!element) continue;
            auto part = get_self<Framework>(element);
            if (part->scopeRoot) continue;
            if (element.Name() == name) return element.try_as<Presenter>();
            if (auto result = existing(*part, name)) return result;
        }
        return nullptr;
    }

    static Presenter part(Control& owner, hstring const& name, bool show, bool header)
    {
        auto root = owner.visual.get().try_as<Element>();
        if (!root) return nullptr;
        auto value = show ? owner.GetTemplateChild(name).try_as<Presenter>() : existing(*get_self<Framework>(root), name);
        if (show && !value && !owner.Template())
        {
            auto panel = root.try_as<Controls::Panel>();
            if (!header)
                if (auto description = owner.GetTemplateChild(L"DescriptionPresenter").try_as<Xaml::UIElement>())
                    panel = Control::node(description).visual_parent().try_as<Controls::Panel>();
            if (panel)
            {
                value = Presenter{};
                value.Name(name);
                if (header) panel.Children().InsertAt(0, value);
                else panel.Children().Append(value);
            }
        }
        if (!value) return nullptr;
        if (show)
        {
            value.Visibility(Xaml::Visibility::Visible);
            return value;
        }
        if (!header) value.Content(nullptr);
        auto impl = get_self<Framework>(value.as<Element>());
        if (impl->defer) Framework::DeferTree(value);
        else if (!owner.Template())
        {
            auto panel = impl->visual_parent().try_as<Controls::Panel>();
            uint32_t index{};
            if (panel && panel.Children().IndexOf(value, index)) panel.Children().RemoveAt(index);
        }
        else value.Visibility(Xaml::Visibility::Collapsed);
        return nullptr;
    }

    static Object error_content(Control& owner, Target const& target, bool compact)
    {
        auto blueprint = target.ErrorTemplate();
        if (!blueprint && !owner.Template())
            if (auto resource = owner.resource(L"DefaultInputValidationErrorTemplate"))
                blueprint = resource->try_as<Xaml::DataTemplate>();
        Object content{ nullptr };
        if (blueprint)
        {
            content = blueprint.LoadContent();
            if (auto element = content.try_as<Element>()) element.DataContext(owner.self());
        }
        else if (!owner.Template())
        {
            Controls::ItemsControl messages;
            messages.ItemsSource(member(owner, L"ValidationErrors"));
            content = messages;
        }
        if (!compact || !content) return content;

        Xaml::DependencyObject icon{ nullptr };
        if (auto resource = owner.resource(L"DefaultCompactErrorIconTemplate"))
            if (auto image = resource->try_as<Xaml::DataTemplate>()) icon = image.LoadContent();
        if (!icon)
        {
            Controls::TextBlock marker;
            marker.Text(L"!");
            marker.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
            icon = marker;
        }
        if (auto tooltip = Controls::ToolTipService::GetToolTip(icon).try_as<Controls::ContentControl>())
            tooltip.Content(content);
        else Controls::ToolTipService::SetToolTip(icon, content);
        return icon;
    }

    void present(Control& owner)
    {
        if (!owner.applied || !owner.visual.get()) return;
        auto target = owner.self().as<Target>();
        auto command = target.as<Controls::IInputValidationControl2>().ValidationCommand();
        auto mode = command ? command.InputValidationMode() : Mode::Default;
        auto kind = command ? command.InputValidationKind() : Kind::Auto;
        if (mode == Mode::Default) mode = target.InputValidationMode();
        if (kind == Kind::Auto) kind = target.InputValidationKind();
        bool enabled = mode != Mode::Disabled;
        bool show = enabled && target.HasValidationErrors();
        bool line = kind == Kind::Inline;
        auto presenter = part(owner, L"ErrorPresenter", show, false);
        owner.go_to_state(!enabled ? L"ValidationDisabled" :
            line ? L"InlineValidationEnabled" : L"CompactValidationEnabled", false);
        owner.go_to_state(!show ? L"ErrorsCleared" : line ? L"InlineErrors" : L"CompactErrors", false);
        if (presenter) presenter.Content(error_content(owner, target, !line));
    }

    void sync_editor(Control& owner, bool detach)
    {
        if (!owner.applied || !owner.visual.get()) return;
        auto target = owner.self().as<Target>();
        auto asb = target.try_as<Controls::AutoSuggestBox>();
        auto combo = target.try_as<Controls::ComboBox>();
        if (!asb && !combo) return;
        auto editor = owner.GetTemplateChild(asb ? L"TextBox" : L"EditableText").try_as<Controls::TextBox>();
        if (!editor) return;

        // Forward into the template layer. A local binding on a custom editor
        // wins, and an editor retained after retemplating loses the old command.
        auto child = get_self<Control>(editor.as<Controls::Control>());
        auto forward = [&](std::wstring_view name, Object const& value)
        {
            if (auto dp = mux::runtime::find_property(editor, name))
                child->update(mux::runtime::descriptor(dp), Control::Source::Template,
                    value ? std::optional<Object>{ value } : std::nullopt);
        };
        bool active = !detach && (asb || combo.IsEditable());
        forward(L"ValidationContext", active ? target.ValidationContext() : nullptr);
        forward(L"ValidationCommand", active ? target.as<Controls::IInputValidationControl2>().ValidationCommand() : nullptr);
    }

    void settings_changed(Control& owner)
    {
        if (!owner.applied || !owner.visual.get()) return;
        auto target = owner.self().as<Target>();
        sync_editor(owner, false);
        // The built-in AutoSuggestBox uses the editor's own header.
        if (!owner.Template() && target.try_as<Controls::AutoSuggestBox>()) return;
        auto context = target.ValidationContext();
        bool required = context && context.IsInputRequired() && (member(owner, L"Header") || member(owner, L"HeaderTemplate"));
        if (auto marker = part(owner, L"RequiredHeaderPresenter", required, true))
        {
            if (!owner.Template()) marker.Content(box_value(L"*"));
#ifdef MUX_PRERELEASE
            bool left = unbox_value_or<Controls::ControlHeaderPlacement>(member(owner, L"HeaderPlacement"),
                Controls::ControlHeaderPlacement::Top) == Controls::ControlHeaderPlacement::Left;
            Controls::Grid::SetRow(marker, left ? 1 : 0);
            Controls::Grid::SetColumn(marker, left ? 0 : 1);
#endif
        }
    }

    void command_changed(Control& owner, Object const& old, Object const& next)
    {
        auto target = owner.self().as<Target>();
        if (old) get_self<InputValidationCommand>(old.as<Command>())->detach(target);
        if (next) get_self<InputValidationCommand>(next.as<Command>())->attach(target);
        else present(owner);
        settings_changed(owner);
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void InputValidationCommand::update(Target const& target) const
    {
        if (auto control = target.try_as<Controls::Control>()) validation::present(*get_self<Control>(control));
    }

    void Control::apply_validation()
    {
        auto input = self().try_as<Controls::IInputValidationControl>();
        if (!input || !input.try_as<Controls::IInputValidationControl2>()) return;
        validation::settings_changed(*this);
        validation::present(*this);
    }
}

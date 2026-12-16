// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"
#include "runtime/Microsoft.UI.Xaml.Input/StandardUICommand/StandardUICommand.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace mux::runtime::commanding
{
    using namespace winrt;

    namespace
    {
        using Element = xaml::FrameworkElement;
        using Command = xaml::Input::XamlUICommand;
        using Accelerator = xaml::Input::KeyboardAccelerator;
        using Converter = xaml::Data::IValueConverter;
        using AP = xaml::Automation::AutomationProperties;
        using Tips = xaml::Controls::ToolTipService;

        void bind_property(Object const& source, hstring const& path, xaml::DependencyObject const& target,
            Identifier const& property, Converter const& converter = nullptr)
        {
            xaml::Data::Binding binding;
            binding.Source(source);
            binding.Path(xaml::PropertyPath(path));
            binding.Mode(xaml::Data::BindingMode::OneWay);
            if (converter) binding.Converter(converter);
            xaml::Data::BindingOperations::SetBinding(target, property, binding);
        }

        struct CommandConverter : implements<CommandConverter, Converter>
        {
            Object Convert(Object const& value, TypeName const&, Object const&, hstring const&)
            {
                if (!value) return nullptr;
                if (auto source = value.try_as<xaml::Controls::IconSource>())
                {
                    xaml::Controls::IconSourceElement icon;
                    icon.IconSource(source);
                    return icon;
                }

                // An accelerator belongs to one element. Copy the collection
                // once but keep each copy bound to the command's original DPs.
                auto copies = make<ObjectVector<Accelerator>>();
                for (auto const& item : value.as<accelerators::List>())
                {
                    Accelerator copy;
                    bind_property(item, L"IsEnabled", copy, Accelerator::IsEnabledProperty());
                    bind_property(item, L"Key", copy, Accelerator::KeyProperty());
                    bind_property(item, L"Modifiers", copy, Accelerator::ModifiersProperty());
                    bind_property(item, L"ScopeOwner", copy, Accelerator::ScopeOwnerProperty());
                    copies.Append(copy);
                }
                return copies;
            }

            Object ConvertBack(Object const&, TypeName const&, Object const&, hstring const&)
            {
                // Command presentation is one-way. A local edit belongs to
                // the control and must never change the original command.
                return unset_value();
            }
        };

        bool empty(Object const& value)
        {
            if (!value || value == unset_value()) return true;
            auto text = value.try_as<hstring>();
            return text && text->empty();
        }
    }

    void validate_for_tree(xaml::Input::ICommand const& command)
    {
        if (auto standard = command.try_as<xaml::Input::StandardUICommand>())
            get_self<xaml::Input::implementation::StandardUICommand>(standard)->validate_for_tree();
    }

    void update_bindings(Element const& target, Object const& previous, Object const& next,
        Identifier const& label, Identifier const& icon)
    {
        auto before = previous.try_as<Command>();
        auto command = next.try_as<Command>();
        if (!before && !command) return;
        if (before)
        {
            // Do not clear a value that the app has since assigned itself.
            for (auto const& dp : { label, icon, accelerators::collection_property(), xaml::UIElement::AccessKeyProperty(),
                AP::HelpTextProperty(), Tips::ToolTipProperty() })
            {
                if (!dp) continue;
                auto expression = target.GetBindingExpression(dp);
                if (expression && expression.ParentBinding().Source() == before) target.ClearValue(dp);
            }
        }
        if (!command) return;
        if (target.XamlRoot()) validate_for_tree(command);
        // Bind before presentation changes can synthesize a shortcut tooltip.
        if (empty(Tips::GetToolTip(target))) bind_property(command, L"Description", target, Tips::ToolTipProperty());
        if (label && empty(target.ReadLocalValue(label))) bind_property(command, L"Label", target, label);
        if (icon && !target.ReadLocalValue(icon).try_as<xaml::Controls::IconElement>())
            bind_property(command, L"IconSource", target, icon, make<CommandConverter>());
        if (command.KeyboardAccelerators().Size() && !accelerators::collection(target).Size())
            bind_property(command, L"KeyboardAccelerators", target, accelerators::collection_property(), make<CommandConverter>());
        if (target.AccessKey().empty()) bind_property(command, L"AccessKey", target, xaml::UIElement::AccessKeyProperty());
        if (AP::GetHelpText(target).empty()) bind_property(command, L"Description", target, AP::HelpTextProperty());
    }
}

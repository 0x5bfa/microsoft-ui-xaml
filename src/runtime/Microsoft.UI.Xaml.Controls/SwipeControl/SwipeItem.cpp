// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SwipeControl/SwipeItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SwipeControl/SwipeItemInvokedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void SwipeItem::InvokeSwipe(Controls::SwipeControl const& control)
    {
        using InvokedHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::SwipeItem, Controls::SwipeItemInvokedEventArgs>;
        auto sender = get_strong().as<Controls::SwipeItem>();
        raise<InvokedHandler>(L"Microsoft.UI.Xaml.Controls.SwipeItem.Invoked", sender, make<SwipeItemInvokedEventArgs>(control));

        // The Invoked handler can replace the command or change the close policy.
        if (auto command = Command())
        {
            auto parameter = CommandParameter();
            if (command.CanExecute(parameter)) command.Execute(parameter);
        }
        if (BehaviorOnInvoked() == SwipeBehaviorOnInvoked::Auto || BehaviorOnInvoked() == SwipeBehaviorOnInvoked::Close)
            control.Close();
    }

    void SwipeItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        DependencyObject::replaced(key, old, next);
        if (&key != &CommandDescriptor) return;
        auto command = next.try_as<Input::XamlUICommand>();
        auto bindCommand = [&](Identifier const& property, hstring const& path)
        {
            auto expression = GetBindingExpression(property);
            if (expression && old && expression.ParentBinding().Source() == old) ClearValue(property);
            if (!command) return;
            auto local = ReadLocalValue(property);
            if (local.try_as<Controls::IconSource>()) return;
            if (auto text = local.try_as<hstring>(); text && !text->empty()) return;
            Data::Binding binding;
            binding.Source(command);
            binding.Path(Xaml::PropertyPath(path));
            binding.Mode(Data::BindingMode::OneWay);
            bind(property, binding);
        };
        bindCommand(TextProperty(), L"Label");
        bindCommand(IconSourceProperty(), L"IconSource");
    }

    Controls::AppBarButton SwipeItem::GenerateControl(Xaml::Style const& style)
    {
        Controls::AppBarButton button;
        if (style) button.Style(style);
        else
        {
            button.MinWidth(68);
            button.MinHeight(40);
            Automation::AutomationProperties::SetAccessibilityView(button, Automation::Peers::AccessibilityView::Raw);
        }
        if (auto background = Background()) button.Background(background);
        if (auto foreground = Foreground()) button.Foreground(foreground);
        if (auto source = IconSource()) button.Icon(source.CreateIconElement());
        button.Label(Text());
        button.Tapped([weak = get_weak()](Object const& sender, Input::TappedRoutedEventArgs const& args)
        {
            if (auto item = weak.get())
            {
                for (auto current = sender.as<Xaml::DependencyObject>(); current; current = Media::VisualTreeHelper::GetParent(current))
                {
                    if (auto owner = current.try_as<Controls::SwipeControl>())
                    {
                        item->InvokeSwipe(owner);
                        args.Handled(true);
                        break;
                    }
                }
            }
        });
        button.PointerPressed([](Object const&, Input::PointerRoutedEventArgs const& args)
        {
            if (args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch) args.Handled(true);
        });
        return button;
    }
}

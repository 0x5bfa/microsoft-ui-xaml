// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ContentControl/ContentControl.h"
#include "controls/ContentPresenter/ContentPresenter.h"
#include "controls/Control/Control.h"
#include "framework/FrameworkTemplate/ControlTemplate/ControlTemplate.h"
#include "controls/UserControl/UserControl.h"
#include "framework/DependencyProperty/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"
#include "framework/FrameworkElement/FrameworkElement.h"
#include "framework/VisualStateManager/VisualStateManager.h"
#include "xaml/hosting/Host.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

#define WINUI_XAML_INTERACTION_1
#include "controls/Control/Control.cpp"
#undef WINUI_XAML_INTERACTION_1

#define WINUI_XAML_INTERACTION
#include "framework/FrameworkTemplate/ControlTemplate/ControlTemplate.cpp"
#undef WINUI_XAML_INTERACTION

#define WINUI_XAML_INTERACTION_2
#include "controls/Control/Control.cpp"
#undef WINUI_XAML_INTERACTION_2

#define WINUI_XAML_INTERACTION
#include "controls/UserControl/UserControl.cpp"
#undef WINUI_XAML_INTERACTION

    static Xaml::UIElement content_visual(IInspectable const& value, Xaml::DataTemplate blueprint,
        Controls::DataTemplateSelector const& selector, Xaml::UIElement const& owner)
    {
        if (!blueprint && selector) blueprint = selector.SelectTemplate(value, owner);
        if (blueprint)
        {
            Xaml::ElementFactoryGetArgs args;
            args.Data(value);
            args.Parent(owner);
            return blueprint.as<Xaml::IElementFactory>().GetElement(args);
        }
        if (!value) return nullptr;
        if (auto child = value.try_as<Xaml::UIElement>()) return child;
        Controls::TextBlock text;
        // Plain content is the owner's label, not a separate input target.
        text.IsHitTestVisible(false);
        text.Text(mux::runtime::item_text(value));
        return text;
    }

#define WINUI_XAML_INTERACTION_1
#include "controls/ContentControl/ContentControl.cpp"
#undef WINUI_XAML_INTERACTION_1

#define WINUI_XAML_INTERACTION
#include "controls/ContentPresenter/ContentPresenter.cpp"
#undef WINUI_XAML_INTERACTION

#define WINUI_XAML_INTERACTION_2
#include "controls/ContentControl/ContentControl.cpp"
#undef WINUI_XAML_INTERACTION_2
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ControlTemplate/ControlTemplate.h"
#include "xaml/Microsoft.UI.Xaml.Controls/UserControl/UserControl.h"
#include "xaml/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

#define WINUI_XAML_INTERACTION_1
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.cpp"
#undef WINUI_XAML_INTERACTION_1

#define WINUI_XAML_INTERACTION
#include "xaml/Microsoft.UI.Xaml.Controls/ControlTemplate/ControlTemplate.cpp"
#undef WINUI_XAML_INTERACTION

#define WINUI_XAML_INTERACTION_2
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.cpp"
#undef WINUI_XAML_INTERACTION_2

#define WINUI_XAML_INTERACTION
#include "xaml/Microsoft.UI.Xaml.Controls/UserControl/UserControl.cpp"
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
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.cpp"
#undef WINUI_XAML_INTERACTION_1

#define WINUI_XAML_INTERACTION
#include "xaml/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.cpp"
#undef WINUI_XAML_INTERACTION

#define WINUI_XAML_INTERACTION_2
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.cpp"
#undef WINUI_XAML_INTERACTION_2
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/DebugSettings/DebugSettings.h"
#include "xaml/Microsoft.UI.Xaml/Application/Application.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Data/Binding/Binding.h"
#include "xaml/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.h"
#include "xaml/Microsoft.UI.Xaml/DataContextChangedEventArgs/DataContextChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "xaml/Microsoft.UI.Xaml.Markup/MarkupExtension/MarkupServices.h"
#include "xaml/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.h"
#include "xaml/Microsoft.UI.Xaml/Setter/Setter.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml.Markup/XamlBindingHelper/XamlBindingHelper.h"
#include <cwctype>

namespace mux::runtime
{
    Identifier registered_property(Object const&, std::wstring_view);
    Identifier find_property(Object const& target, std::wstring_view name)
    {
        for (auto key : properties)
            if (!key->attached && key->name == name && key->applies(target)) return property(*key);
        return registered_property(target, name);
    }
}

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    using namespace mux::runtime;

    namespace collections = winrt::Windows::Foundation::Collections;
    using Items = collections::IVector<Object>;
    using Observable = collections::IObservableVector<Object>;
    using Map = collections::IMap<hstring, Object>;
    using ObservableMap = collections::IObservableMap<hstring, Object>;

    static TypeName binding_type(Identifier const& dp)
    {
        auto const& key = descriptor(dp);
        if (key.initial) return markup::target_member(dp).Type().UnderlyingType();
        // Dynamically registered properties have no entry in the XAML table.
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
        return { key.validate == &validate_value<int32_t> ? L"Int32" : L"Object", Kind::Primitive };
    }

    static Object binding_value(Identifier const& dp, Object const& value, Object const& previous)
    {
        auto const& key = descriptor(dp);
        try
        {
            // Keep the DP-specific conversions (e.g. pixels to GridLength)
            // and the identity of assignable objects, including collection views.
            auto converted = converted_value(key.xbfProperty, value, previous);
            key.validate(converted);
            return converted;
        }
        catch (hresult_error const& error)
        {
            if (error.code() != E_INVALIDARG && error.code() != E_NOINTERFACE &&
                error.code() != TYPE_E_TYPEMISMATCH) throw;
        }
        if (!value) return unset_value();
        try
        {
            auto converted = Markup::implementation::XamlBindingHelper::ConvertValue(binding_type(dp), value);
            key.validate(converted);
            return converted;
        }
        catch (hresult_invalid_argument const&) { return unset_value(); }
    }

#define WINUI_XAML_VALUES_1
#include "xaml/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.cpp"
#undef WINUI_XAML_VALUES_1

    // Leave the prefix subscribed when a later segment is missing. A null intermediate
    // or an empty collection may become usable on a subsequent change notification.
#define WINUI_XAML_VALUES_2
#include "xaml/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.cpp"
#undef WINUI_XAML_VALUES_2
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using namespace mux::runtime;
    using Expr = Data::implementation::BindingExpression;

#define WINUI_XAML_VALUES_1
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_VALUES_1

#define WINUI_XAML_FROM_VALUES_1
#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.cpp"
#undef WINUI_XAML_FROM_VALUES_1

#define WINUI_XAML_VALUES_2
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_VALUES_2

#define WINUI_XAML_FROM_VALUES_2
#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.cpp"
#undef WINUI_XAML_FROM_VALUES_2

#define WINUI_XAML_VALUES_3
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.cpp"
#undef WINUI_XAML_VALUES_3

#define WINUI_XAML_VALUES
#include "xaml/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.cpp"
#undef WINUI_XAML_VALUES
}

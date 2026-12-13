// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.BindingExpression.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct BindingExpression : BindingExpressionT<BindingExpression, BindingExpressionBase>
    {
        using Identifier = Xaml::DependencyProperty;
        using Element = Xaml::FrameworkElement;
        using Source = Xaml::DependencyObject;
        using Value = mux::runtime::Object;
        BindingExpression(Element const& owner, Identifier const& property, Data::Binding const& binding) :
            target(owner), dp(property) { definition.set(binding); }
        ~BindingExpression();
        Value DataItem() { return item.get(); }
        Data::Binding ParentBinding() { return definition.get(); }
        void UpdateSource();
        void refresh();
        void disconnect() noexcept;
        void detach() noexcept { disconnect(); target = {}; }
        bool busy{};
        weak_ref<Element> target;
        Identifier dp;
        mux::runtime::tracker_ref<Data::Binding> definition{ tracking };
        mux::runtime::tracker_ref<Value> item{ tracking };
        struct Subscription
        {
            weak_ref<Source> source;
            Identifier dp;
            int64_t token;
        };
        std::vector<Subscription> subscriptions;
    };
}

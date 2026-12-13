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
            explicit Subscription(mux::runtime::Lifetime& tracking) : source(tracking), member(tracking) {}
            mux::runtime::tracker_ref<Value> source;
            mux::runtime::tracker_ref<Data::ICustomProperty> member;
            Identifier dp{ nullptr };
            Value index{ nullptr };
            event_token token{};
            bool vector{};
            Value read();
            void write(Value const&);
            void disconnect();
        };
        bool step(Value&, std::wstring_view&, bool);
        bool resolved{};
        std::vector<std::unique_ptr<Subscription>> subscriptions;
    };
}

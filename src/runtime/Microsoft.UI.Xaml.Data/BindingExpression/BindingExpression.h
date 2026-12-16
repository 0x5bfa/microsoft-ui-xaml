// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Data/BindingExpressionBase/BindingExpressionBase.h"
#include "Data.BindingExpression.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct BindingExpression : BindingExpressionT<BindingExpression, BindingExpressionBase>
    {
        using Identifier = Xaml::DependencyProperty;
        using Element = Xaml::FrameworkElement;
        using Source = Xaml::DependencyObject;
        using Value = mux::runtime::Object;
        BindingExpression(Source const& owner, Identifier const& property, Data::Binding const& binding,
            Element const& parent) : target(owner), templatedParent(parent), dp(property) { definition.set(binding); }
        ~BindingExpression();
        Value DataItem()
        {
            if (auto source = relative.get()) return source;
            return item.get();
        }
        weak_ref<Source> relative;
        Data::Binding ParentBinding() { return definition.get(); }
        void UpdateSource();
        void configure_source_trigger(Source const& owner);
        void target_changed();
        void refresh();
        void disconnect() noexcept;
        void detach() noexcept { lostFocus.revoke(); disconnect(); target = {}; }
        bool busy{};
        weak_ref<Source> target;
        weak_ref<Element> templatedParent;
        Identifier dp;
        mux::runtime::tracker_ref<Data::Binding> definition{ tracking };
        mux::runtime::tracker_ref<Value> item{ tracking };
        struct Subscription
        {
            explicit Subscription(mux::runtime::Lifetime& tracking) : source(tracking), member(tracking) {}
            // A binding must not keep its own target or its template owner alive.
            weak_ref<Source> relative;
            mux::runtime::tracker_ref<Value> source;
            Value current()
            {
                if (auto value = relative.get()) return value;
                return source.get();
            }
            mux::runtime::tracker_ref<Data::ICustomProperty> member;
            Identifier dp{ nullptr };
            Value index{ nullptr };
            event_token token{};
            enum class Collection : uint8_t { None, Vector, Map } collection{};
            bool viewPrefix{};
            bool currency{};
            Value read();
            void write(Value const&);
            void disconnect();
        };
        // CollectionViewSource supplies a view even for a pathless binding.
        // Keep the prefix subscribed while View is null or has no current item.
        Value resolve_collection_source(Value const& value, bool observe)
        {
            auto source = value.try_as<Data::CollectionViewSource>();
            if (!source) return value;
            if (observe)
            {
                auto entry = std::make_unique<Subscription>(tracking);
                entry->source.set(source);
                entry->viewPrefix = true;
                entry->dp = Data::CollectionViewSource::ViewProperty();
                entry->token.value = source.RegisterPropertyChangedCallback(entry->dp,
                    [weak = public_weak<BindingExpression>()](auto const&, auto const&)
                    {
                        if (auto self = weak.get()) self->refresh();
                    });
                subscriptions.push_back(std::move(entry));
            }
            return source.View();
        }
        static Value evaluate(Value, std::wstring_view);
        bool step(Value&, std::wstring_view&, bool);
        bool resolved{};
        bool sourceUpdatePending{};
        Data::UpdateSourceTrigger sourceTrigger{};
        Xaml::UIElement::LostFocus_revoker lostFocus;
        std::vector<std::unique_ptr<Subscription>> subscriptions;
    };
}

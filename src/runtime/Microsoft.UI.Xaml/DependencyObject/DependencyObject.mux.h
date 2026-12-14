// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DependencyObject.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEvent/RoutedEvent.mux.h"
#include "runtime/lifetime/Lifetime.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DependencyObject : mux::runtime::Tracked<DependencyObject,
        DependencyObjectT<DependencyObject, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Object = mux::runtime::Object;
        using Identifier = mux::runtime::Identifier;
        using Property = mux::runtime::Property;
        using Callback = Xaml::DependencyPropertyChangedCallback;

        using Expression = Data::BindingExpression;
        void bind(Identifier const&, Data::BindingBase const&, Xaml::FrameworkElement const& templatedParent = nullptr);
        Expression GetBindingExpression(Identifier const&);
        void refresh_bindings();
        Object GetValue(Identifier const& dp);
        Object GetAnimationBaseValue(Identifier const& dp) { return effective(mux::runtime::descriptor(dp), Source::Local); }
        Object ReadLocalValue(Identifier const& dp);
        void SetValue(Identifier const& dp, Object const& value);
        void ClearValue(Identifier const& dp);
        int64_t RegisterPropertyChangedCallback(Identifier const& dp, Callback const& callback);
        void UnregisterPropertyChangedCallback(Identifier const& dp, int64_t token);
        winrt::Windows::UI::Core::CoreDispatcher Dispatcher() { return nullptr; }
        UI::Dispatching::DispatcherQueue DispatcherQueue() { return tracking.dispatcher(); }

        template<class Handler>
        event_token AddEvent(std::wstring_view name, Handler const& handler, bool handledToo = false)
        {
            tracking.check_thread();
            if (!handler) throw hresult_invalid_argument();
            auto item = std::make_unique<Event<Handler>>(tracking, name, handler);
            item->handledToo = handledToo;
            auto token = ++m_token;
            m_events.emplace(token, std::move(item));
            retain_publication();
            return event_token{ token };
        }
        void RemoveEvent(std::wstring_view name, event_token token) noexcept;

        template<class Handler>
        static Xaml::RoutedEvent event_id(std::wstring_view name)
        {
            return RoutedEvent::get(name, [](DependencyObject& owner, std::wstring_view event, Object const& value, bool too)
            {
                return owner.AddEvent(event, value.as<Handler>(), too);
            });
        }

        template<class Handler, class Sender, class Args>
        void raise(std::wstring_view name, Sender const& sender, Args const& args)
        {
            raise_before<Handler>(name, sender, args, m_token);
        }

        bool has_handler(std::wstring_view name) const
        {
            return std::any_of(m_events.begin(), m_events.end(),
                [&](auto const& entry) { return entry.second->name == name; });
        }

        template<class Handler, class Sender, class Args>
        void queue_event(std::wstring_view name, Sender const& sender, Args const& args,
            UI::Dispatching::DispatcherQueuePriority priority = UI::Dispatching::DispatcherQueuePriority::Low)
        {
            if (!has_handler(name)) return;
            auto dispatch = [self = get_strong(), name, sender, args, limit = m_token]
            {
                self->raise_before<Handler>(name, sender, args, limit);
            };
            if (auto queue = DispatcherQueue())
                queue.TryEnqueue(priority, dispatch);
            else dispatch();
        }

        template<class Handler, class Sender, class Args>
        void raise_before(std::wstring_view name, Sender const& sender, Args const& args, int64_t limit)
        {
            int64_t last{};
            for (;;)
            {
                auto it = m_events.upper_bound(last);
                if (it == m_events.end() || it->first > limit) break;
                last = it->first;
                if (it->second->name != name) continue;
                auto item = dynamic_cast<Event<Handler>*>(it->second.get());
                if (!item) continue;
                if constexpr (requires { args.Handled(); })
                    if (args.Handled() && !item->handledToo) continue;
                item->handler.get()(sender, args);
            }
        }

        enum class Source { Inherited, Style, Template, Local, Animation, Coercion };
        void update(Property const&, Source, std::optional<Object> const&);
        void initialize(Property const& key, Object const& value)
        {
            tracking.check_thread();
            key.validate(value);
            m_values[int(Source::Inherited)].try_emplace(&key, tracking).first->second.set(value);
        }
        virtual Object initial(Property const& key) { return mux::runtime::initial_value(key); }
    protected:
        virtual void replacing(Property const&, Object const&, Object const&) {}
        virtual void replaced(Property const&, Object const&, Object const&) {}
        virtual void local_write(Property const&, bool);
        std::map<Property const*, mux::runtime::tracker_ref<Expression>> bindings;
        virtual void changed(Property const&) {}
        virtual void retain_publication() {}

    private:
        struct Subscription
        {
            Subscription(mux::runtime::Lifetime& owner, Property const& property, Callback const& handler) :
                property(property), callback(owner) { callback.set(handler); }

            Property const& property;
            mux::runtime::tracker_ref<Callback> callback;
        };

        struct EventBase
        {
            explicit EventBase(std::wstring_view value) : name(value) {}
            virtual ~EventBase() = default;
            std::wstring_view name;
            bool handledToo{};
        };
        template<class Handler>
        struct Event : EventBase
        {
            Event(mux::runtime::Lifetime& owner, std::wstring_view name, Handler const& value) :
                EventBase(name), handler(owner) { handler.set(value); }
            mux::runtime::tracker_ref<Handler> handler;
        };

        Object effective(Property const&, Source top = Source::Coercion);
        void notify(Property const& property, Identifier const& dp, Object const&, Object const&);
        int64_t m_token{};
        std::map<Property const*, mux::runtime::tracker_ref<Object>> m_values[int(Source::Coercion) + 1];
        std::map<int64_t, Subscription> m_callbacks;
        std::map<int64_t, std::unique_ptr<EventBase>> m_events;
    };
}

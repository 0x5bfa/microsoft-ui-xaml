// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/HasValidationErrorsChangedEventArgs/HasValidationErrorsChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationCommand/InputValidationControl.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InputValidationError/InputValidationErrorEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Data/CollectionViewSource/ViewList.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::validation
{
    namespace views = Data::implementation::views;
    namespace wc = winrt::Windows::Foundation::Collections;

    // A single set of tracked slots backs the typed, editable private API and
    // the read-only IObservableVector<Object> used by ItemsSource and Binding.
    struct ErrorCollection : views::Tracked<ErrorCollection, Errors, wc::IVector<Error>, wc::IIterable<Error>>
    {
        using Handler = wc::VectorChangedEventHandler<Error>;
        using Change = wc::CollectionChange;
        using Action = Controls::InputValidationErrorEventAction;
        using Storage = views::ViewList<Object>;

        ErrorCollection(Control& control, Property const& flag, Objects const& values) :
            owner(control.get_weak()), hasErrors(flag)
        {
            items.set(values);
        }

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token token) noexcept { events.remove(token); }
        uint32_t Size() { return items.get().Size(); }
        Error GetAt(uint32_t index) { return items.get().GetAt(index).as<Error>(); }
        bool IndexOf(Error const& item, uint32_t& index) { return items.get().IndexOf(item, index); }
        uint32_t GetMany(uint32_t start, array_view<Error> result)
        {
            auto values = items.get();
            uint32_t n{};
            while (start < values.Size() && n < result.size()) result[n++] = values.GetAt(start++).as<Error>();
            return n;
        }
        auto GetView()
        {
            std::vector<Error> result;
            result.reserve(Size());
            for (auto const& item : items.get()) result.push_back(item.as<Error>());
            return single_threaded_vector<Error>(std::move(result)).GetView();
        }
        auto First() { return GetView().First(); }
        void InsertAt(uint32_t i, Error const& value) { edit(Change::ItemInserted, i, { &value, 1 }); }
        void SetAt(uint32_t i, Error const& value) { edit(Change::ItemChanged, i, { &value, 1 }); }
        void Append(Error const& value) { InsertAt(Size(), value); }
        void RemoveAt(uint32_t i) { edit(Change::ItemRemoved, i, {}); }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void ReplaceAll(array_view<Error const> values) { edit(Change::Reset, 0, values); }
        void Clear() { ReplaceAll({}); }

    private:
        weak_ref<Control> owner;
        Property const& hasErrors;
        mux::runtime::tracker_ref<Objects> items{ tracking };
        mux::runtime::CollectionEvent<Handler> events{ tracking };

        void edit(Change change, uint32_t index, array_view<Error const> added)
        {
            auto sender = get_strong().as<Errors>();
            auto list = items.get();
            auto next = views::snapshot(list);
            auto count = change == Change::Reset ? next.size() : change == Change::ItemInserted ? 0u : 1u;
            if (index > next.size() || count > next.size() - index) throw hresult_out_of_bounds();
            std::vector<Error> removed;
            for (size_t i = 0; i < count; ++i) removed.push_back(next[index + i].as<Error>());
            for (auto const& item : added) if (!item) throw hresult_invalid_argument();
            auto first = next.erase(next.begin() + index, next.begin() + index + count);
            if (!added.empty()) next.insert(first, added.begin(), added.end());
            auto storage = get_self<Storage>(list);
            storage->assign(next);

            // Commit the new contents before calling out. A handler can remove
            // this error, release the control or throw without invalidating any
            // pending event payload or leaving the two projections out of sync.
            views::Failure failure;
            if (auto control = owner.get())
            {
                auto target = control->self().as<Target>();
                bool any = !next.empty();
                if (any != target.HasValidationErrors())
                {
                    failure.attempt([&] { control->update(hasErrors, Control::Source::Inherited, box_value(any)); });
                    failure.attempt([&] { present(*control); });
                    failure.attempt([&] {
                        control->raise<HasHandler>(hasEvent, target, make<HasValidationErrorsChangedEventArgs>(any));
                    });
                }
                auto raise = [&](Action action, Error const& error)
                {
                    failure.attempt([&] {
                        control->raise<ErrorHandler>(errorEvent, target, make<InputValidationErrorEventArgs>(action, error));
                    });
                };
                for (auto const& item : removed) raise(Action::Removed, item);
                for (size_t i = 0; i < added.size(); ++i) raise(Action::Added, next[index + i].as<Error>());
            }
            failure.attempt([&] { storage->notify(change, index); });
            failure.attempt([&] { events.notify(sender, make<mux::runtime::VectorChangeArgs>(change, index)); });
            failure.check();
        }
    };

    Errors create_errors(Control& owner, Property const& collection, Property const& flag)
    {
        auto list = make<ErrorCollection::Storage>();
        auto result = make<ErrorCollection>(owner, flag, list);
        owner.initialize(collection, list);
        return result;
    }
}

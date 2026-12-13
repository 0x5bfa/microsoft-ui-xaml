// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RefreshRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RefreshRequestedEventArgs : mux::runtime::Tracked<RefreshRequestedEventArgs,
        RefreshRequestedEventArgsT<RefreshRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Deferral = winrt::Windows::Foundation::Deferral;
        explicit RefreshRequestedEventArgs(Deferral const& value) { completion.set(value); }

        Deferral GetDeferral()
        {
            tracking.check_thread();
            Deferral result([pin = get_strong()] { pin->complete(); });
            ++pending;
            return result;
        }

        template<class Sender, class Owner>
        static void dispatch(Owner& owner, std::wstring_view name, Deferral const& callback)
        {
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Sender, Controls::RefreshRequestedEventArgs>;
            auto args = make_self<RefreshRequestedEventArgs>(callback);
            // A synchronous Complete in one handler must leave time for the
            // remaining handlers to obtain their own deferrals.
            ++args->pending;
            try
            {
                owner.template raise<Handler>(name, owner.self().template as<Sender>(), args.as<Controls::RefreshRequestedEventArgs>());
            }
            catch (...)
            {
                args->complete();
                throw;
            }
            args->complete();
        }

    private:
        void complete()
        {
            tracking.check_thread();
            if (--pending == 0)
            {
                auto callback = completion.get();
                completion.set(nullptr);
                if (callback) callback.Complete();
            }
        }
        uint32_t pending{};
        mux::runtime::tracker_ref<Deferral> completion{ tracking };
    };
}

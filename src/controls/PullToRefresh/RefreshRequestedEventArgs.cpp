// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.RefreshRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    RefreshRequestedEventArgs::RefreshRequestedEventArgs(Deferral const& value) { completion.set(value); }

    RefreshRequestedEventArgs::Deferral RefreshRequestedEventArgs::GetDeferral()
    {
            tracking.check_thread();
            Deferral result([pin = get_strong()] { pin->complete(); });
            ++pending;
            return result;
        }

    void RefreshRequestedEventArgs::complete()
    {
            tracking.check_thread();
            if (--pending == 0)
            {
                auto callback = completion.get();
                completion.set(nullptr);
                if (callback) callback.Complete();
            }
        }
}

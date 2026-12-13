// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ViewList.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    inline void validate_culture(hstring const& name)
    {
        if (!name.empty() && (name.size() >= LOCALE_NAME_MAX_LENGTH || !IsValidLocaleName(name.c_str())))
            throw hresult_invalid_argument(L"Culture must be a valid language tag.");
    }

    struct Deferral : Tracked<Deferral, wf::IClosable>
    {
        explicit Deferral(Value const& owner, std::function<void()> close) : finish(std::move(close)) { target.set(owner); }
        void Close()
        {
            tracking.check_thread();
            if (auto pin = target.get())
            {
                target.set(nullptr);
                finish();
            }
        }

    private:
        Ref<Value> target{ tracking };
        std::function<void()> finish;
    };

    struct Flag
    {
        explicit Flag(bool& value) : flag(value), old(std::exchange(value, true)) {}
        ~Flag() { flag = old; }
        bool& flag;
        bool old;
    };

    using SortList = List<Data::SortDescription>;
    using GroupList = List<Data::GroupDescription>;
    using Paths = List<hstring>;
    using Request = wf::IReference<bool>;
    using Shape = Data::ICollectionViewShaping;
    using Live = Data::ICollectionViewLiveShaping;
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Each event owns a separate count, including one reference for event
    // dispatch. Completing a deferral inside a handler cannot resume it early.
    struct DialogEventState
    {
        explicit DialogEventState(std::function<void(bool)> callback) : continuation(std::move(callback)) {}

        template<class Deferral>
        static auto defer(std::shared_ptr<DialogEventState> const& state)
        {
            state->check_thread();
            if (!state->dispatching) throw hresult_illegal_method_call();
            auto deferral = make<Deferral>(state);
            ++state->outstanding;
            return deferral;
        }

        void finish_dispatch()
        {
            dispatching = false;
            complete();
        }

        void complete()
        {
            if (--outstanding == 0)
            {
                auto resume = std::move(continuation);
                resume(cancel);
            }
        }

        void check_thread() const
        {
            if (GetCurrentThreadId() != thread) throw hresult_wrong_thread();
        }

        bool cancel{};

    private:
        std::function<void(bool)> continuation;
        DWORD const thread{ GetCurrentThreadId() };
        uint32_t outstanding{ 1 };
        bool dispatching{ true };
    };

    struct DialogDeferral
    {
        explicit DialogDeferral(std::shared_ptr<DialogEventState> const& state) : pending(state) {}
        void complete()
        {
            if (!pending) throw hresult_error(E_FAIL);
            pending->check_thread();
            std::exchange(pending, nullptr)->complete();
        }
    private:
        std::shared_ptr<DialogEventState> pending;
    };
}

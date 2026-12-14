// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.PickerFlyoutBase.mux.g.h"
#include <coroutine>

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct PickerFlyoutBase : generated::PickerFlyoutBaseT<PickerFlyoutBase>
    {
        virtual void OnConfirmed() { Hide(); }
        virtual bool ShouldShowConfirmationButtons() { return true; }
        bool confirm() override;
        void dismissed() override;
    protected:
        void complete(Object const&);
        Controls::Control present(Xaml::UIElement const& content, bool buttons);
        Controls::StackPanel panel_for(Xaml::UIElement const& content, bool buttons, bool dateTime = false);
        Controls::StackPanel field(weak_ref<Controls::TextBlock>& label, hstring const& name,
            std::function<void(PickerFlyoutBase&, int)>);
        Controls::Button action(hstring const&, std::function<void(PickerFlyoutBase&)>);

        template<class T>
        winrt::Windows::Foundation::IAsyncOperation<T> show(Xaml::FrameworkElement target)
        {
            validate_show(target);
            return begin_show<T>(std::move(target));
        }

    private:
        void validate_show(Xaml::FrameworkElement const&);

        template<class T>
        winrt::Windows::Foundation::IAsyncOperation<T> begin_show(Xaml::FrameworkElement target)
        {
            auto lifetime = get_strong();
            auto request = std::make_shared<Request>();
            pending = request;
            try
            {
                auto cancel = co_await get_cancellation_token();
                auto queue = UI::Dispatching::DispatcherQueue::GetForCurrentThread();
                auto thread = GetCurrentThreadId();
                cancel.callback([weak = get_weak(), queue, thread, operation = std::weak_ptr(request)]
                {
                    auto stop = [weak, operation]
                    {
                        if (auto owner = weak.get())
                            if (auto token = operation.lock(); token && token == owner->pending) owner->close(true);
                    };
                    if (GetCurrentThreadId() == thread) stop();
                    else if (queue) queue.TryEnqueue(stop);
                });
                // The coroutine frame can outlive completion through IAsyncOperation.
                // FlyoutBase owns the target only while the flyout is open.
                ShowAt(std::exchange(target, nullptr));
                if (!request->ready && !IsOpen()) throw hresult_illegal_method_call();
                co_await Wait{ *request };
                if (cancel()) throw hresult_canceled();
                if constexpr (std::is_same_v<T, bool>) co_return !!request->result;
                else if constexpr (std::is_same_v<T, int32_t>) co_return unbox_value<int32_t>(request->result);
                else co_return request->result.template try_as<T>();
            }
            catch (...)
            {
                if (pending == request) pending.reset();
                throw;
            }
        }

        struct Request
        {
            Object result{ nullptr };
            std::coroutine_handle<> resume;
            bool ready{};
        };
        struct Wait
        {
            Request& request;
            bool await_ready() const noexcept { return request.ready; }
            void await_suspend(std::coroutine_handle<> continuation) noexcept { request.resume = continuation; }
            void await_resume() const noexcept {}
        };
        std::shared_ptr<Request> pending;
        bool confirming{};
    };
}

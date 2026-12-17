// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DragOperationDeferral.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DragOperationDeferral::DragOperationDeferral(std::shared_ptr<Pending> state) : pending(std::move(state)) {}

    void DragOperationDeferral::Complete()
    {
            auto state = std::exchange(pending, {});
            if (!state) throw hresult_illegal_method_call();
            state->complete();
        }
}

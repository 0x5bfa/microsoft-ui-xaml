// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CommandBarOverflowPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CommandBarOverflowPresenter : generated::CommandBarOverflowPresenterT<CommandBarOverflowPresenter>
    {
        Object initial(Property const&) override;
        Visual default_content() override;
        void update_state(bool) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void display_mode(bool full, bool up);
        weak_ref<Controls::CommandBar> bar;
    private:
        bool fullWidth{}, openUp{};
    };
}

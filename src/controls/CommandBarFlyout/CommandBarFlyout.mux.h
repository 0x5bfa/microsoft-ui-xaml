// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CommandBarFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CommandBarFlyout : generated::CommandBarFlyoutT<CommandBarFlyout>
    {
        CommandBarFlyout();
        Object initial(Property const&) override;
        Controls::Control CreatePresenter() override;
        void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void dismissed() override;
    private:
        using Bar = Primitives::CommandBarFlyoutCommandBar;
        using Commands = winrt::Windows::Foundation::Collections::IObservableVector<Controls::ICommandBarElement>;
        using ChangeArgs = winrt::Windows::Foundation::Collections::IVectorChangedEventArgs;
        void synchronize(bool primary, ChangeArgs const& change = nullptr);
        void expand(Bar const&);
        void closing_requested(Primitives::FlyoutBaseClosingEventArgs const&);
        mux::runtime::tracker_ref<Bar> current{ tracking };
        Commands::VectorChanged_revoker primaryChanged, secondaryChanged;
        Primitives::FlyoutBase::Closing_revoker closingEvent;
        Media::Animation::Timeline::Completed_revoker completed;
        bool animatingClose{}, afterAnimation{};
    };
}

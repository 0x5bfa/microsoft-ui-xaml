// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.StandardUICommand.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct StandardUICommand : generated::StandardUICommandT<StandardUICommand>
    {
        StandardUICommand() = default;
        explicit StandardUICommand(Input::StandardUICommandKind const& kind) { Kind(kind); }
        void replaced(Property const&, Object const&, Object const&) override;
        void validate_for_tree();

    private:
        void populate(Input::StandardUICommandKind kind);
        void set_accelerator(winrt::Windows::System::VirtualKey key, winrt::Windows::System::VirtualKeyModifiers modifiers);

        bool m_ownsLabel{ true };
        bool m_ownsIcon{ true };
        bool m_ownsDescription{ true };
        bool m_ownsAccelerator{ true };
        bool m_settingDefaults{};
        winrt::Windows::System::VirtualKey m_previousKey{};
        winrt::Windows::System::VirtualKeyModifiers m_previousModifiers{};
    };
}

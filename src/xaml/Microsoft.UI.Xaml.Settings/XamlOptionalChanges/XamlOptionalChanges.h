// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Settings.XamlOptionalChanges.g.h"

namespace winrt::Microsoft::UI::Xaml::Settings::implementation
{
    struct XamlOptionalChanges : XamlOptionalChangesT<XamlOptionalChanges>
    {
        static bool EnableChange(XamlChangeId id);
        static bool DisableChange(XamlChangeId id);
        static bool IsChangeEnabled(XamlChangeId id);
        static bool IsLocked();
        static bool Lock();
        static void reset_for_tests();

    private:
        // Lock and updates share one atomic word so initialization and opt-in cannot race.
        static constexpr uint32_t locked = 1u << 31;
        inline static std::atomic<uint32_t> state{};

        template<class Id>
        static constexpr uint32_t mask(Id id)
        {
            switch (id)
            {
            case Id::IconNoGridOptimization: return 1u;
            case Id::OptimizeApplyStyles: return 2u;
            case Id::DefaultStyleOptimizations: return 4u;
            case Id::DeferContextFlyoutInit: return 8u;
            case Id::CollectionMoveNotifications: return 16u;
            default:
                if constexpr (requires { Id::GamepadKeyRouting; })
                    if (id == Id::GamepadKeyRouting) return 32u;
                return 0;
            }
        }

        static bool update(XamlChangeId id, bool enable);
    };
}

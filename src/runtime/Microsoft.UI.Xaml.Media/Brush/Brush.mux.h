// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Brush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct Brush : generated::BrushT<Brush>
    {
        using Animation = UI::Composition::ICompositionAnimationBase;
        using Info = UI::Composition::AnimationPropertyInfo;
        void StartAnimation(Animation const&);
        void StopAnimation(Animation const&);
        void PopulatePropertyInfo(hstring const&, Info const&);
        virtual void PopulatePropertyInfoOverride(hstring const&, Info const&);
        std::set<hstring> lightTargets;
        event<delegate<bool>> invalidated;

        void changed(Property const& property) override
        {
            invalidated(property.name == L"GradientStops");
        }
    };
}

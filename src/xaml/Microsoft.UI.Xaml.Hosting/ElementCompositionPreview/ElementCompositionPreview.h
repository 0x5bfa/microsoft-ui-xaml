// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.ElementCompositionPreview.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct ElementCompositionPreview : ElementCompositionPreviewT<ElementCompositionPreview>
    {
        using Element = Xaml::UIElement;
        using Visual = UI::Composition::Visual;
        using Animation = UI::Composition::ICompositionAnimationBase;
        using Properties = UI::Composition::CompositionPropertySet;
        static Visual GetElementVisual(Element const&);
        static Visual GetElementChildVisual(Element const&);
        static void SetElementChildVisual(Element const&, Visual const&);
        static void SetImplicitShowAnimation(Element const&, Animation const&);
        static void SetImplicitHideAnimation(Element const&, Animation const&);
        static void SetIsTranslationEnabled(Element const&, bool);
        static Properties GetScrollViewerManipulationPropertySet(Controls::ScrollViewer const&);
        static Properties GetPointerPositionPropertySet(Element const&);
    };
}

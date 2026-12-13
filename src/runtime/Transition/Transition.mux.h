// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.Transition.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct Transition : generated::TransitionT<Transition, winrt::composable, Animation::ITransitionPrivate>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        static Xaml::UIElement source(Animation::Storyboard const&, Xaml::UIElement const& fallback);
        static void prepare(Animation::Storyboard const&, Xaml::UIElement const& proxy);
        static Span stagger(Animation::Transition const&, uint32_t index);
        static void items_reordered(Controls::ItemsControl const&, uint32_t count);
        static void items_changed(Controls::ItemsControl const&, winrt::Windows::Foundation::Collections::CollectionChange);
        virtual bool ParticipatesInTransition(Xaml::UIElement const&, Xaml::TransitionTrigger const&)
        {
            throw hresult_not_implemented();
        }

        virtual void CreateStoryboard(Xaml::UIElement const&, winrt::Windows::Foundation::Rect const&,
            winrt::Windows::Foundation::Rect const&, Xaml::TransitionTrigger const&,
            winrt::Windows::Foundation::Collections::IVector<Animation::Storyboard> const&, Xaml::TransitionParent&)
        {
            throw hresult_not_implemented();
        }
    };
}

namespace winrt::Microsoft::UI::Xaml::Media::Animation::factory_implementation
{
    struct Transition : implements<Transition, winrt::Windows::Foundation::IActivationFactory,
        Animation::ITransitionFactory, Animation::ITransitionFactoryPrivate>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.Media.Animation.Transition"; }
        Object ActivateInstance() const { return make<implementation::Transition>(); }
        Animation::Transition CreateInstance(Object const& outer, Object& inner)
        {
            return winrt::impl::composable_factory<implementation::Transition>::CreateInstance<Animation::Transition>(outer, inner);
        }
    };
}

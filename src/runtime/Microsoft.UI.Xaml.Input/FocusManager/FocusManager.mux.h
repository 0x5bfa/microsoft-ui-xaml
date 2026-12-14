// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FocusManager.g.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    template<class Base> struct FocusFactory;

    struct FocusManager : FocusManagerT<FocusManager>
    {
        template<class Base> using Factory = FocusFactory<Base>;
        static Xaml::XamlRoot active_root();
        using Target = Xaml::DependencyObject;
        using Element = Xaml::UIElement;
        using Options = Input::FindNextElementOptions;
        using Direction = FocusNavigationDirection;
        using Result = winrt::Windows::Foundation::IAsyncOperation<Input::FocusMovementResult>;
        using Rect = mux::runtime::Rect;
        template<class T> using Handler = winrt::Windows::Foundation::EventHandler<T>;

        static Result TryFocusAsync(Target, Xaml::FocusState);
        static Result TryMoveFocusAsync(Direction);
        static Result TryMoveFocusAsync(Direction, Options);
        static bool TryMoveFocus(Direction);
        static bool TryMoveFocus(Direction, Options const&);
        static Target FindNextElement(Direction);
        static Target FindFirstFocusableElement(Target const&);
        static Target FindLastFocusableElement(Target const&);
        static Target FindNextElement(Direction, Options const&);
        static Element FindNextFocusableElement(Direction);
        static Element FindNextFocusableElement(Direction, Rect const&);
        static mux::runtime::Object GetFocusedElement();
        static mux::runtime::Object GetFocusedElement(Xaml::XamlRoot const&);
        static event_token GotFocus(Handler<Input::FocusManagerGotFocusEventArgs> const&);
        static void GotFocus(event_token const&) noexcept;
        static event_token LostFocus(Handler<Input::FocusManagerLostFocusEventArgs> const&);
        static void LostFocus(event_token const&) noexcept;
        static event_token GettingFocus(Handler<Input::GettingFocusEventArgs> const&);
        static void GettingFocus(event_token const&) noexcept;
        static event_token LosingFocus(Handler<Input::LosingFocusEventArgs> const&);
        static void LosingFocus(event_token const&) noexcept;
        static event_token FocusedElementRemoved(Input::FocusedElementRemovedEventHandler const&);
        static void FocusedElementRemoved(event_token const&) noexcept;
        static Target removed(Element const& old, Element const& proposed);
        static Element focus_visual(Target const&);
        static Target search(Direction, Options const&, bool ignoreClipping, bool ignoreCone);
        static Target search_from(Direction, mux::runtime::Object const&, Rect, Rect, bool, bool);
        static void engage(mux::runtime::Object const&);
        static bool set_focused(Target const&, Xaml::FocusState, bool, bool, Direction, bool);
    };

    // Preserve the generated public statics and expose the additional interface
    // on the same activation factory identity.
    template<class D, class T>
    struct FocusFactory<factory_implementation::FocusManagerT<D, T>> :
        factory_implementation::FocusManagerT<D, T, Input::IFocusManagerStaticsPrivate>
    {
        using Object = mux::runtime::Object;
        using Rect = mux::runtime::Rect;
        using Direction = Input::FocusNavigationDirection;
        event_token FocusedElementRemoved(Input::FocusedElementRemovedEventHandler const& handler)
        {
            return T::FocusedElementRemoved(handler);
        }
        void FocusedElementRemoved(event_token const& token) noexcept { T::FocusedElementRemoved(token); }
        Object FindNextFocusWithSearchRootIgnoreEngagement(Direction direction, Object const& root)
        {
            return T::search_from(direction, root, {}, {}, true, false);
        }
        Object FindNextFocusWithSearchRootIgnoreEngagementWithHintRect(Direction direction, Object const& root,
            Rect const& hint, Rect const& exclusion)
        {
            return T::search_from(direction, root, hint, exclusion, true, false);
        }
        Object FindNextFocusWithSearchRootIgnoreEngagementWithClip(Direction direction, Object const& root,
            bool ignoreClipping, bool ignoreCone)
        {
            return T::search_from(direction, root, {}, {}, ignoreClipping, ignoreCone);
        }
        void SetEngagedControl(Object const& value) { T::engage(value); }
        bool SetFocusedElement(Xaml::DependencyObject const& target, Xaml::FocusState state, bool animate, bool force,
            Direction direction, bool requestActivation)
        {
            return T::set_focused(target, state, animate, force, direction, requestActivation);
        }
    };
}

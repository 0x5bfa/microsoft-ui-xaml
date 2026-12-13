// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FocusManager.g.h"
#include "runtime/WinRT/Host.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FocusManager : FocusManagerT<FocusManager>
    {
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
    };
}

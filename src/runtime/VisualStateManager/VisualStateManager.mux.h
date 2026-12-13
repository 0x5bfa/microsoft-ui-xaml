// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "VisualStateManager.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct VisualStateManager : generated::VisualStateManagerT<VisualStateManager>
    {
        using Groups = winrt::Windows::Foundation::Collections::IVector<Xaml::VisualStateGroup>;
        using Control = Controls::Control;
        using Element = Xaml::FrameworkElement;
        using State = Xaml::VisualState;
        using Group = Xaml::VisualStateGroup;
        static Groups GetVisualStateGroups(Element const&);
        static bool GoToState(Control const&, hstring const&, bool);
        static void evaluate(Element const&, mux::runtime::Size);
        static bool change(Control const&, Element const&, hstring const&, bool);
        void RaiseCurrentStateChanging(Group const&, State const&, State const&, Control const&);
        void RaiseCurrentStateChanged(Group const&, State const&, State const&, Control const&);
        virtual bool GoToStateCore(Control const&, Element const&, hstring const&, Group const&, State const&, bool);
    };
}

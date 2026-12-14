// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"

namespace mux::runtime
{
    using ManipulationMode = xaml::Input::ManipulationModes;
    using Motion = xaml::Input::implementation::ManipulationSample;

    // One recognizer owns all contacts on a target, including the transition
    // from a one-finger pan to a pinch and back.
    struct ManipulationGesture : std::enable_shared_from_this<ManipulationGesture>
    {
        using Mode = ManipulationMode;
        using Delta = input::ManipulationDelta;
        using Recognizer = input::GestureRecognizer;
        using Inertia = xaml::Input::ManipulationInertiaStartingRoutedEventArgs;
        using Timer = winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer;

        winrt::weak_ref<Visual> target, container;
        Mode mode{};
        bool system{}, started{}, finished{};
        Motion sample;
        bool feed(PointerAction, PointerState&, bool platform);
        void finish();
        void abandon();
        bool has(Mode flag) const { return (mode & flag) != Mode::None; }

    private:
        bool handled{}, complete{}, processing{};
        Recognizer recognizer{ nullptr };
        Timer timer{ nullptr };
        Point pivot{};
        float radius{};
        std::map<uint32_t, Point> points;
        Point initial{};
        uint64_t timestamp{};
        int rail{};
        void initialize(bool platform);
        void recognize();
        void move(input::PointerPoint const&);
        void start();
        void update();
        void accumulate();
        void coast();
        void tick(double ms);
        Point relative(Point) const;
        Inertia inertia();
        input::ManipulationVelocities slowdown{};
        float diameter{};
    };

    struct DirectManipulation
    {
        static ManipulationMode modes(Visual const&, input::PointerDeviceType);
        static bool redirect(Visual const&, input::PointerPoint const&);
        static bool cancel(Visual const&, bool pending);
        static void begin(Visual const&);
        static void update(Visual const&, Motion const&, bool final);
    };
}

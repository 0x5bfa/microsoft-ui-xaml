// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.ApplicationModel.Background.h>
#include "Media.Imaging.XamlRenderingBackgroundTask.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    using BackgroundTask = winrt::Windows::ApplicationModel::Background::IBackgroundTask;

    struct XamlRenderingBackgroundTask : mux::runtime::Tracked<XamlRenderingBackgroundTask,
        XamlRenderingBackgroundTaskT<XamlRenderingBackgroundTask, BackgroundTask,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Instance = winrt::Windows::ApplicationModel::Background::IBackgroundTaskInstance;

        // The desktop WinUI contract exposes IBackgroundTask through QI,
        // but rejects activation by a background task host before dispatch.
        void Run(Instance const&)
        {
            throw hresult_error(E_UNEXPECTED, L"XamlRenderingBackgroundTask is not available yet in WinUI 3.");
        }

        // The base override deliberately does nothing. Derived tasks own OnRun.
        virtual void OnRun(Instance const&) {}
    };
}

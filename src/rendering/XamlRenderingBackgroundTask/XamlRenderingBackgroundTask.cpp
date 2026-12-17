// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Imaging.XamlRenderingBackgroundTask.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    void XamlRenderingBackgroundTask::Run(Instance const&)
    {
            throw hresult_error(E_UNEXPECTED, L"XamlRenderingBackgroundTask is not available yet in WinUI 3.");
        }

    void XamlRenderingBackgroundTask::OnRun(Instance const&) {}
}

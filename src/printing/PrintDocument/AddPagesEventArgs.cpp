// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Printing.AddPagesEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    AddPagesEventArgs::AddPagesEventArgs(Options const& options)
    {
            m_options.set(options);
        }

    AddPagesEventArgs::Options AddPagesEventArgs::PrintTaskOptions()
    {
            tracking.check_thread();
            return m_options.get();
        }
}

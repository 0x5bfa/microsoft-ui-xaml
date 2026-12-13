// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::implementation::sound
{
    struct Cue
    {
        ElementSoundKind kind{};
        double volume{};
        winrt::Windows::Foundation::Numerics::float3 position{};
    };

    struct Session;
    std::shared_ptr<Session> create(bool spatial);
    void play(std::shared_ptr<Session> const&, Cue const&);
    void close(std::shared_ptr<Session>&);
}

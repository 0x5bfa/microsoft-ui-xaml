// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <cstdint>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
namespace DirectUI { enum class ElementSoundKind : uint8_t; }

namespace XamlInteractionSound
{
    _Check_return_ HRESULT RequestInteractionSoundForElement(_In_ DirectUI::ElementSoundKind sound, _In_ CDependencyObject* pControl);

    _Check_return_ HRESULT PlayInteractionSound();
}

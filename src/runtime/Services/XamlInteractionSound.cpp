// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlInteractionSound.h"
#include <ElementSoundPlayerService_Partial.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlInteractionSound
{
    _Check_return_ HRESULT RequestInteractionSoundForElement(_In_ DirectUI::ElementSoundKind sound, _In_ CDependencyObject* pControl)
    {
        return DirectUI::ElementSoundPlayerService::RequestInteractionSoundForElementStatic(sound, pControl);
    }

    _Check_return_ HRESULT PlayInteractionSound()
    {
        return DirectUI::ElementSoundPlayerService::PlayInteractionSoundStatic();
    }
}

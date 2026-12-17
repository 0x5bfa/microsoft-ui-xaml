// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEXTCONTENT)
    Documents::InlineCollection Paragraph::Inlines()
    {
        if (!inlines.get())
        {
            auto list = make_self<InlineCollection>();
            list->attach(self());
            inlines.set(list.as<Documents::InlineCollection>());
        }
        return inlines.get();
    }
#else
#include "Documents.Paragraph.factory.g.inl"
#endif

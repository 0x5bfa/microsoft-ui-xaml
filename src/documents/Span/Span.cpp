// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEXTCONTENT)
    Documents::InlineCollection Span::Inlines()
    {
        if (!inlines.get())
        {
            auto list = make_self<InlineCollection>();
            list->attach(self());
            inlines.set(list.as<Documents::InlineCollection>());
        }
        return inlines.get();
    }

    void Span::Inlines(Documents::InlineCollection const& list)
    {
        auto old = inlines.get();
        if (old == list) return;
        if (list) get_self<InlineCollection>(list)->attach(self());
        if (old) get_self<InlineCollection>(old)->attach(nullptr);
        inlines.set(list);
        invalidate();
    }
#else
#include "Documents.Span.factory.g.inl"
#endif

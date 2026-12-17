// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEXTCONTENT)
    void InlineCollection::attach(Target const& parent) { attach_children(*this, parent); }
#else
#include "Documents.InlineCollection.factory.g.inl"
#endif

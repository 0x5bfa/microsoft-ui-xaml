// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEXTCONTENT)
    void BlockCollection::attach(Target const& parent) { attach_children(*this, parent); }
#else
#include "Documents.BlockCollection.factory.g.inl"
#endif

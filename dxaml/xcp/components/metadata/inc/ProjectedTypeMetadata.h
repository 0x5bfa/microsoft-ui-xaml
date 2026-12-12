// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/base.h>
#include "xstring_ptr.h"

namespace DirectUI
{
    template <typename T>
    constexpr xstring_ptr_storage ProjectedTypeFullName() noexcept
    {
        constexpr auto name = winrt::name_of<T>();
        return XSTRING_PTR_STORAGE2(name.data(), static_cast<UINT32>(name.size()));
    }

    template <typename T>
    constexpr xstring_ptr_storage ProjectedTypeName() noexcept
    {
        constexpr auto fullName = winrt::name_of<T>();
        constexpr auto name = fullName.substr(fullName.find_last_of(L'.') + 1);
        return XSTRING_PTR_STORAGE2(name.data(), static_cast<UINT32>(name.size()));
    }

    template <typename T>
    constexpr IID ProjectedTypeId() noexcept
    {
        constexpr auto& id = winrt::guid_of<T>();
        return { id.Data1, id.Data2, id.Data3,
            { id.Data4[0], id.Data4[1], id.Data4[2], id.Data4[3], id.Data4[4], id.Data4[5], id.Data4[6], id.Data4[7] } };
    }
}

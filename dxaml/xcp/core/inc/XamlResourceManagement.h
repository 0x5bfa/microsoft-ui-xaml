// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <NamespaceAliases.h>
#include <sal.h>
#include <winerror.h>

namespace Microsoft::WRL { template<class T> class ComPtr; }
XAML_ABI_NAMESPACE_BEGIN
namespace Microsoft::Windows::ApplicationModel::Resources { struct IResourceManager; }
XAML_ABI_NAMESPACE_END

namespace XamlResourceManagement
{
    _Check_return_ HRESULT GetResourceManagerOverrideFromApp(_Out_ wrl::ComPtr<mwar::IResourceManager>& resourceManager);
}

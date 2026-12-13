// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Debugger.h"

namespace mux::diagnostics
{
    struct Bounds
    {
        float x, y, width, height;
    };

    struct Node
    {
        Value object;
        Value lifetime;
        std::wstring name;
        DWORD thread{};
        Address parent{}, root{};
        Bounds bounds{};
        bool visual{}, detached{};
        std::vector<Address> children;
        std::map<std::wstring, std::wstring> properties;
    };

    struct Snapshot
    {
        explicit Snapshot(Debugger& debugger);
        void inspect(Node& node);
        Node& get(Address address);

        Debugger& debugger;
        std::map<Address, Node> nodes;
        std::map<Address, Address> owners;
        size_t missing{};
    };
}

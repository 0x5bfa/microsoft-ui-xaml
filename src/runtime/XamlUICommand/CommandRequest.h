// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CommandContext.h"

namespace mux::runtime
{
    template<class D, class Base>
    struct CommandRequest : CommandEventArgs<D, Base>
    {
        explicit CommandRequest(Object const& parameter) :
            CommandEventArgs<D, Base>(focused_command_context())
        {
            m_parameter.set(parameter);
        }

        Object Parameter() { return m_parameter.get(); }

    private:
        tracker_ref<Object> m_parameter{ this->tracking };
    };
}

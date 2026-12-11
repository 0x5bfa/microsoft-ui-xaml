// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <ComTemplates.h>

#include "CDependencyObject.h"
#include "DependencyObjectTraits.h"
#include "DependencyObjectTraits.g.h"

class IXamlPredicate
    : public CDependencyObject
{
protected:
    IXamlPredicate(_In_ CCoreServices* core)
        : CDependencyObject(core)
    {}

public:
    virtual bool Evaluate(_In_ std::vector<xstring_ptr>& args) = 0;
};

class CIsApiContractPresentPredicate
    : public IXamlPredicate
{
public:
    // Creation method
    DECLARE_UNIFIED_CREATE();

    // CDependencyObject overrides
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CIsApiContractPresentPredicate>::Index;
    }

    bool Evaluate(_In_ std::vector<xstring_ptr>& args) override;

private:
    CIsApiContractPresentPredicate(_In_ CCoreServices* core)
        : IXamlPredicate(core)
    {}
};

class CIsApiContractNotPresentPredicate
    : public IXamlPredicate
{
public:
    // Creation method
    DECLARE_UNIFIED_CREATE();

    // CDependencyObject overrides
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CIsApiContractNotPresentPredicate>::Index;
    }

    bool Evaluate(_In_ std::vector<xstring_ptr>& args) override;

private:
    CIsApiContractNotPresentPredicate(_In_ CCoreServices* core)
        : IXamlPredicate(core)
    {}
};

class CIsPropertyPresentPredicate
    : public IXamlPredicate
{
public:
    // Creation method
    DECLARE_UNIFIED_CREATE();

    // CDependencyObject overrides
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CIsPropertyPresentPredicate>::Index;
    }

    bool Evaluate(_In_ std::vector<xstring_ptr>& args) override;

private:
    CIsPropertyPresentPredicate(_In_ CCoreServices* core)
        : IXamlPredicate(core)
    {}
};

class CIsPropertyNotPresentPredicate
    : public IXamlPredicate
{
public:
    // Creation method
    DECLARE_UNIFIED_CREATE();

    // CDependencyObject overrides
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CIsPropertyNotPresentPredicate>::Index;
    }

    bool Evaluate(_In_ std::vector<xstring_ptr>& args) override;

private:
    CIsPropertyNotPresentPredicate(_In_ CCoreServices* core)
        : IXamlPredicate(core)
    {}
};

class CIsTypePresentPredicate
    : public IXamlPredicate
{
public:
    // Creation method
    DECLARE_UNIFIED_CREATE();

    // CDependencyObject overrides
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CIsTypePresentPredicate>::Index;
    }

    bool Evaluate(_In_ std::vector<xstring_ptr>& args) override;

private:
    CIsTypePresentPredicate(_In_ CCoreServices* core)
        : IXamlPredicate(core)
    {}
};

class CIsTypeNotPresentPredicate
    : public IXamlPredicate
{
public:
    // Creation method
    DECLARE_UNIFIED_CREATE();

    // CDependencyObject overrides
    KnownTypeIndex GetTypeIndex() const override
    {
        return DependencyObjectTraits<CIsTypeNotPresentPredicate>::Index;
    }

    bool Evaluate(_In_ std::vector<xstring_ptr>& args) override;

private:
    CIsTypeNotPresentPredicate(_In_ CCoreServices* core)
        : IXamlPredicate(core)
    {}
};
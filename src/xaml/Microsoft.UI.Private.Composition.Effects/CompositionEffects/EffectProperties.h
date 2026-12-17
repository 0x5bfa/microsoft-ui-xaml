// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

// Keep WinRT accessors and the D2D mapping tables next to the defaults.
#define EFFECT_SOURCE(Name, Index) \
    Input Name() const { return sources[Index]; } \
    void Name(Input const& value) { sources[Index] = value; }

#define EFFECT_PROPERTY(Name, Type, Initial, Valid) \
    private: \
    Type m_##Name = Initial; \
    public: \
    Type Name() const { return m_##Name; } \
    void Name(Type const& value) \
    { \
        if (!(Valid)) throw hresult_invalid_argument(); \
        m_##Name = value; \
    } \
    static Object read_##Name(Self const& effect, Mapping mapping) { return encode(effect.Name(), mapping); }

#define EFFECT_READ(Name, Index, Conversion, Getter) \
    { L"" #Name, Index, interop::GRAPHICS_EFFECT_PROPERTY_MAPPING_##Conversion, &read_##Getter }
#define EFFECT_MAP(Name, Index, Conversion) EFFECT_READ(Name, Index, Conversion, Name)

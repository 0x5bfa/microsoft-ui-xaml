// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Archived AKParserUnitTests inputs and acceptance expectations.

run(L"access-key-parser-empty", [&] { verify({ L"" }, false); });
run(L"access-key-parser-unicode-case", [&] { verify({ L"\x00d1", L"\x00f1" }, true); });
run(L"access-key-parser-invalid-sequences", [&]
{
    verify({ L"S+CtRL a", L"ALT + A", L"CONTROL T", L"S\x200b", L"a\t", L"1234567" }, false);
});
run(L"access-key-parser-invalid-characters", [&]
{
    verify({ L"\t", L"\r", L"\n", L"\0", L" ", L"\x200b" }, false);
});
run(L"access-key-parser-single-character", [&] { verify({ L"S" }, true); });
run(L"access-key-parser-multiple-characters", [&] { verify({ L"SA", L"BAM", L"D0" }, true); });
run(L"access-key-parser-east-asian", [&] { verify({ L"\x0e1f", L"\x30c1" }, true); });

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Inspection.h"

#include <cmath>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace mux::diagnostics
{
    namespace
    {
        // The same JSON is emitted to WinDbg and embedded in an inert script
        // element. Escape UTF-16 code units, including U+2028 and unpaired
        // surrogates, and never allow target strings to close the element.
        std::wstring quote(std::wstring_view text)
        {
            std::wstring result = L"\"";
            for (auto ch : text)
            {
                if (ch < 32 || ch > 126 || ch == L'<' || ch == L'>' || ch == L'&')
                    result += std::format(L"\\u{:04x}", static_cast<unsigned>(ch));
                else
                {
                    if (ch == L'"' || ch == L'\\') result += L'\\';
                    result += ch;
                }
            }
            return result + L"\"";
        }

        std::wstring coordinate(float value)
        {
            return std::isfinite(value) ? std::format(L"{}", value) : L"null";
        }

        void appendNode(std::wstring& json, Node const& node)
        {
            auto const& b = node.bounds;
            json += L"{\"name\":" + quote(node.name) + L",\"address\":" + quote(hex(node.object.address));
            json += L",\"thread\":" + quote(hex(node.thread)) + L",\"properties\":{\"ActualRect\":{\"left\":";
            json += coordinate(b.x) + L",\"top\":" + coordinate(b.y);
            json += L",\"width\":" + coordinate(b.width) + L",\"height\":" + coordinate(b.height) + L"}";
            for (auto const& [name, value] : node.properties)
                json += L"," + quote(name) + L":" + quote(value);
            json += L"},\"children\":[";
            bool first = true;
            for (auto child : node.children)
            {
                if (!first) json += L",";
                first = false;
                json += quote(hex(child));
            }
            json += L"]}";
        }

        void save(Debugger& debugger, std::wstring const& json)
        {
            auto module = reinterpret_cast<HMODULE>(&__ImageBase);
            auto resource = FindResourceW(module, MAKEINTRESOURCEW(101), RT_RCDATA);
            if (!resource) throw Error{ L"Missing HTML viewer resource" };
            auto contents = static_cast<char const*>(LockResource(LoadResource(module, resource)));
            if (!contents) throw Error{ L"Unable to load HTML viewer" };
            std::string_view html(contents, SizeofResource(module, resource));
            constexpr std::string_view marker = "<!--TREE-->";
            auto insert = html.find(marker);
            if (insert == std::string_view::npos) throw Error{ L"Invalid HTML viewer resource" };

            wchar_t directory[MAX_PATH + 1]{};
            auto length = GetTempPathW(ARRAYSIZE(directory), directory);
            if (!length || length >= ARRAYSIZE(directory)) throw Error{ L"Cannot locate temporary directory" };
            auto path = std::format(L"{}WinUI-tree-{}-{}.html", directory, GetCurrentProcessId(), GetTickCount64());
            auto file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) throw Error{ L"Cannot create " + path, HRESULT_FROM_WIN32(GetLastError()) };
            struct Close
            {
                HANDLE file;
                ~Close() { CloseHandle(file); }
            } close{ file };
            auto write = [&](std::string_view data)
            {
                DWORD bytes{};
                if (!WriteFile(file, data.data(), static_cast<DWORD>(data.size()), &bytes, nullptr) || bytes != data.size())
                    throw Error{ L"Cannot write " + path };
            };
            write(html.substr(0, insert));
            // quote() makes the payload ASCII, which is also valid UTF-8.
            std::string buffer;
            for (auto ch : json)
            {
                buffer += static_cast<char>(ch);
                if (buffer.size() == 65536)
                {
                    write(buffer);
                    buffer.clear();
                }
            }
            if (!buffer.empty()) write(buffer);
            write(html.substr(insert + marker.size()));
            debugger.print(L"Visual tree written to " + path + L"\n");
        }
    }

    void explore(Debugger& debugger, std::string_view args, bool html)
    {
        bool jsonOnly = false;
        if (!html && (args == "true" || args.starts_with("true ") || args == "false" || args.starts_with("false ")))
        {
            jsonOnly = args.starts_with("true");
            args.remove_prefix(jsonOnly ? 4 : 5);
            while (args.starts_with(' ')) args.remove_prefix(1);
        }

        Snapshot snapshot(debugger);
        std::vector<std::pair<Address, size_t>> pending;
        if (!args.empty())
        {
            auto& root = snapshot.get(number(args));
            if (!root.visual) throw Error{ L"Expected a UIElement" };
            pending.emplace_back(root.object.address, 0);
        }
        else
        {
            for (auto const& [address, node] : snapshot.nodes)
                if (node.visual && node.root && !node.parent && !node.detached) pending.emplace_back(address, 0);
        }

        if (pending.empty())
            throw Error{ L"No attached visual roots. Use !xamlthreads or supply a UIElement address." };
        std::wstring json = L"{\"nodes\":[";
        std::set<Address> visited;
        while (!pending.empty())
        {
            debugger.interrupt();
            auto [address, depth] = pending.back();
            pending.pop_back();
            if (!visited.insert(address).second) continue;
            auto& node = snapshot.nodes.at(address);
            try
            {
                snapshot.inspect(node);
            }
            catch (Error const& error)
            {
                if (error.result == E_ABORT) throw;
                node.properties[L"Read error"] = error.message;
                ++snapshot.missing;
            }
            if (!html && !jsonOnly)
            {
                auto const& b = node.bounds;
                debugger.print(std::format(L"{}{} {}  ({}, {}, {}, {})\n",
                    std::wstring(std::min<size_t>(depth, 64) * 2, L' '), node.name, hex(address), b.x, b.y, b.width, b.height));
            }
            if (visited.size() != 1) json += L",";
            appendNode(json, node);
            if (json.size() > 64 * 1024 * 1024) throw Error{ L"Tree exceeds 64 MiB. Specify a subtree address." };
            for (auto it = node.children.rbegin(); it != node.children.rend(); ++it)
                pending.emplace_back(*it, depth + 1);
        }
        json += L"],\"incomplete\":" + std::to_wstring(snapshot.missing) + L"}\n";
        if (html) save(debugger, json);
        else debugger.print(json);
    }
}

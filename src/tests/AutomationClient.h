// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <UIAutomation.h>
#include <atomic>
#include <cstdio>
#include <source_location>
#include <string>

namespace test::automation
{
    using namespace winrt;

    template<class T> void require(T const& value, std::source_location location = std::source_location::current())
    {
        if (!value)
        {
            std::fprintf(stderr, "UI Automation check failed at line %u\n", location.line());
            throw hresult_error(E_FAIL);
        }
    }

    inline com_ptr<IUIAutomationElement> find_element(IUIAutomation* client, IUIAutomationElement* root,
        wchar_t const* valueText, PROPERTYID property = UIA_AutomationIdPropertyId)
    {
        VARIANT value{};
        value.vt = VT_BSTR;
        value.bstrVal = check_pointer(SysAllocString(valueText));
        com_ptr<IUIAutomationCondition> condition;
        auto hr = client->CreatePropertyCondition(property, value, condition.put());
        VariantClear(&value);
        check_hresult(hr);
        com_ptr<IUIAutomationElement> result;
        check_hresult(root->FindFirst(TreeScope_Descendants, condition.get(), result.put()));
        require(result);
        return result;
    }

    struct Invoked : implements<Invoked, IUIAutomationEventHandler>
    {
        handle signal{ check_pointer(CreateEventW(nullptr, TRUE, FALSE, nullptr)) };
        std::atomic<int> calls{};
        HRESULT STDMETHODCALLTYPE HandleAutomationEvent(IUIAutomationElement*, EVENTID id) noexcept final
        {
            if (id == UIA_Invoke_InvokedEventId)
            {
                ++calls;
                SetEvent(signal.get());
            }
            return S_OK;
        }
    };

    inline void inspect_window(HWND hwnd)
    {
        init_apartment(apartment_type::multi_threaded);
        {
            auto client = create_instance<IUIAutomation>(__uuidof(CUIAutomation8));
            com_ptr<IUIAutomationElement> element;
            check_hresult(client->ElementFromHandle(hwnd, element.put()));
            auto command = find_element(client.get(), element.get(), L"inspect");
            BSTR name{};
            check_hresult(command->get_CurrentName(&name));
            bool matches = name && std::wstring_view(name) == L"Inspect";
            SysFreeString(name);
            require(matches);
            RECT bounds{};
            check_hresult(command->get_CurrentBoundingRectangle(&bounds));
            require(bounds.right - bounds.left == 160 && bounds.bottom - bounds.top == 40);
            com_ptr<IUIAutomationInvokePattern> invoke;
            check_hresult(command->GetCurrentPatternAs(UIA_InvokePatternId, __uuidof(IUIAutomationInvokePattern), invoke.put_void()));
            require(invoke);
            auto listener = make_self<Invoked>();
            check_hresult(client->AddAutomationEventHandler(UIA_Invoke_InvokedEventId,
                command.get(), TreeScope_Element, nullptr, listener.get()));
            check_hresult(invoke->Invoke());
            auto received = WaitForSingleObject(listener->signal.get(), 5000);
            check_hresult(client->RemoveAutomationEventHandler(UIA_Invoke_InvokedEventId, command.get(), listener.get()));
            if (received != WAIT_OBJECT_0 || listener->calls != 1)
                std::fprintf(stderr, "Invoke event wait %lu, callbacks %d\n", received, listener->calls.load());
            require(received == WAIT_OBJECT_0 && listener->calls == 1);
            auto item = find_element(client.get(), element.get(), L"switch");
            com_ptr<IUIAutomationTogglePattern> pattern;
            check_hresult(item->GetCurrentPatternAs(UIA_TogglePatternId, __uuidof(IUIAutomationTogglePattern), pattern.put_void()));
            require(pattern);
            check_hresult(pattern->Toggle());
            ::ToggleState state{};
            check_hresult(pattern->get_CurrentToggleState(&state));
            require(state == ToggleState_On);
        }
        uninit_apartment();
    }

    inline void inspect_navigation(HWND hwnd)
    {
        init_apartment(apartment_type::multi_threaded);
        {
            auto client = create_instance<IUIAutomation>(__uuidof(CUIAutomation8));
            com_ptr<IUIAutomationElement> root;
            check_hresult(client->ElementFromHandle(hwnd, root.put()));
            auto nav = find_element(client.get(), root.get(), L"navigation");
            auto first = find_element(client.get(), nav.get(), L"first");
            auto second = find_element(client.get(), nav.get(), L"second");
            com_ptr<IUIAutomationSelectionPattern> selection;
            check_hresult(nav->GetCurrentPatternAs(UIA_SelectionPatternId, __uuidof(IUIAutomationSelectionPattern), selection.put_void()));
            require(selection);
            BOOL flag{};
            check_hresult(selection->get_CurrentCanSelectMultiple(&flag));
            require(!flag);
            check_hresult(selection->get_CurrentIsSelectionRequired(&flag));
            require(!flag);
            auto pattern = [&](auto const& element, std::wstring_view text)
            {
                BSTR name{};
                check_hresult(element->get_CurrentName(&name));
                bool matches = name && text == name;
                SysFreeString(name);
                require(matches);
                CONTROLTYPEID type{};
                check_hresult(element->get_CurrentControlType(&type));
                require(type == UIA_ListItemControlTypeId);
                com_ptr<IUnknown> invoke;
                check_hresult(element->GetCurrentPattern(UIA_InvokePatternId, invoke.put()));
                require(!invoke);
                com_ptr<IUIAutomationSelectionItemPattern> item;
                check_hresult(element->GetCurrentPatternAs(UIA_SelectionItemPatternId,
                    __uuidof(IUIAutomationSelectionItemPattern), item.put_void()));
                require(item);
                com_ptr<IUIAutomationElement> parent;
                check_hresult(item->get_CurrentSelectionContainer(parent.put()));
                check_hresult(client->CompareElements(parent.get(), nav.get(), &flag));
                require(flag);
                return item;
            };
            auto a = pattern(first, L"First");
            auto b = pattern(second, L"Second");
            auto verify = [&](IUIAutomationElement* target)
            {
                com_ptr<IUIAutomationElementArray> items;
                check_hresult(selection->GetCurrentSelection(items.put()));
                int size{};
                if (items) check_hresult(items->get_Length(&size));
                require(size == (target ? 1 : 0));
                if (target)
                {
                    com_ptr<IUIAutomationElement> current;
                    check_hresult(items->GetElement(0, current.put()));
                    check_hresult(client->CompareElements(current.get(), target, &flag));
                    require(flag);
                }
                check_hresult(a->get_CurrentIsSelected(&flag));
                require(!!flag == (target == first.get()));
                check_hresult(b->get_CurrentIsSelected(&flag));
                require(!!flag == (target == second.get()));
            };
            verify(nullptr);
            check_hresult(a->Select());
            verify(first.get());
            check_hresult(a->Select());
            verify(first.get());
            check_hresult(b->AddToSelection());
            verify(second.get());
            check_hresult(b->RemoveFromSelection());
            verify(nullptr);
        }
        uninit_apartment();
    }

    inline void inspect_stack_panel(HWND hwnd)
    {
        init_apartment(apartment_type::multi_threaded);
        {
            auto client = create_instance<IUIAutomation>(__uuidof(CUIAutomation8));
            com_ptr<IUIAutomationElement> root;
            check_hresult(client->ElementFromHandle(hwnd, root.put()));
            auto panel = find_element(client.get(), root.get(), L"stackPanel", UIA_NamePropertyId);

            RECT bounds{};
            check_hresult(panel->get_CurrentBoundingRectangle(&bounds));
            require(bounds.right - bounds.left == 100 && bounds.bottom - bounds.top == 100);
        }
        uninit_apartment();
    }

    // A second process keeps UI Automation's client proxies separate from the provider.
    inline void inspect_process_with_mode(HWND hwnd, std::wstring_view mode)
    {
        wchar_t path[32768]{};
        require(GetModuleFileNameW(nullptr, path, ARRAYSIZE(path)));
        auto arguments = std::wstring(L"\"") + path + L"\" ";
        arguments += mode;
        arguments += L" " + std::to_wstring(reinterpret_cast<uintptr_t>(hwnd));
        STARTUPINFOW startup{ sizeof(startup) };
        PROCESS_INFORMATION process{};
        check_bool(CreateProcessW(path, arguments.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
            nullptr, nullptr, &startup, &process));
        handle client{ process.hProcess }, thread{ process.hThread };
        auto deadline = GetTickCount64() + 20000;
        while (WaitForSingleObject(client.get(), 0) == WAIT_TIMEOUT)
        {
            if (GetTickCount64() > deadline)
            {
                std::fprintf(stderr, "UI Automation client timed out\n");
                TerminateProcess(client.get(), ERROR_TIMEOUT);
                throw hresult_error(HRESULT_FROM_WIN32(ERROR_TIMEOUT));
            }
            MsgWaitForMultipleObjectsEx(0, nullptr, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
        DWORD exitCode{};
        require(GetExitCodeProcess(client.get(), &exitCode) && exitCode == 0);
    }

    inline void inspect_process(HWND hwnd, bool navigation = false)
    {
        inspect_process_with_mode(hwnd, navigation ? L"--navigation-client" : L"--automation-client");
    }
}

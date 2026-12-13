// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Microsoft.UI.Xaml.Controls;
#if CSWINRT2
using WinRT;
#else
using WindowsRuntime.InteropServices;
#endif

[assembly: System.Runtime.Versioning.SupportedOSPlatform("windows")]

internal static unsafe partial class LifetimeTests
{
    private const string Host = "WinUI.TestHost";
    [DllImport(Host)] private static extern int Factory(char* name, Guid* iid, void** value);
    [DllImport(Host)] private static extern void* NativeButton();
    [DllImport(Host)] private static extern int Hold(void* value);
    [DllImport(Host)] private static extern void Drain();
    [DllImport(Host)] private static extern void Close();

    private sealed partial class Derived : Button {}
    private sealed class Handler { public object Owner; }
    private static Button root;

    private static Button FromNative()
    {
        var ptr = NativeButton();
#if CSWINRT2
        try { return (Button)MarshalInspectable<object>.FromAbi((IntPtr)ptr); }
        finally { Marshal.Release((IntPtr)ptr); }
#else
        try { return (Button)WindowsRuntimeMarshal.ConvertToManaged(ptr); }
        finally { WindowsRuntimeMarshal.Free(ptr); }
#endif
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static WeakReference[] Create(string mode)
    {
        Button button = mode switch
        {
            "native" => FromNative(),
            "derived" => new Derived(),
            "managed" => new Button(),
            _ => throw new ArgumentOutOfRangeException(nameof(mode))
        };
        root = button;
        var handler = new Handler { Owner = button };
        button.Content = handler;
        if (!ReferenceEquals(button.Content, handler)) throw new Exception("Content identity changed.");
#if CSWINRT2
        var ptr = MarshalInspectable<object>.FromManaged(button);
        try { Marshal.ThrowExceptionForHR(Hold((void*)ptr)); }
        finally { MarshalInspectable<object>.DisposeAbi(ptr); }
#else
        var ptr = WindowsRuntimeMarshal.ConvertToUnmanaged(button);
        try { Marshal.ThrowExceptionForHR(Hold(ptr)); }
        finally { WindowsRuntimeMarshal.Free(ptr); }
#endif
        return new[] { new WeakReference(button), new WeakReference(handler) };
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static void Check(WeakReference[] references, bool expected)
    {
        for (int i = 0; i < 8; i++)
        {
            GC.Collect(2, GCCollectionMode.Forced, true, true);
            GC.WaitForPendingFinalizers();
            Drain();
        }
        Console.WriteLine($"button={references[0].IsAlive}, handler={references[1].IsAlive}");
        foreach (var reference in references)
            if (reference.IsAlive != expected) throw new Exception("Unexpected reachability");
    }

    [STAThread]
    public static int Main(string[] args)
    {
#if CSWINRT2
        ActivationFactory.ActivationHandler = (name, iid) =>
        {
            void* result = null;
            fixed (char* text = name) Marshal.ThrowExceptionForHR(Factory(text, &iid, &result));
            return (IntPtr)result;
        };
#else
        WindowsRuntimeActivationFactory.SetWindowsRuntimeActivationHandler((string name, in Guid iid, out void* p) =>
        {
            var local = iid;
            void* result = null;
            int hr;
            fixed (char* text = name) hr = Factory(text, &local, &result);
            p = result;
            return hr;
        });
#endif

        var objects = Create(args[0]);
        Check(objects, true);
        if (args[1] == "managed") Marshal.ThrowExceptionForHR(Hold(null));
        else root = null;
        Check(objects, true);
        root = null;
        Marshal.ThrowExceptionForHR(Hold(null));
        Check(objects, false);
        Close();
        return 0;
    }
}

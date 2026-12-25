using ColourbratorDesktop.ViewModels;
using Reloaded.Memory.Extensions;
using Reloaded.Memory.Sigscan.Definitions.Structs;
using Reloaded.Memory.Structs;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;
//using Reloaded.Hooks.Definitions.X86;
//using CallingConventions = Process.NET.Native.Types.CallingConventions;
using static ColourbratorDesktop.ViewModels.MainViewModel;

namespace ColourbratorDesktop.MagicQ;

public class RemoteFunction<T> : IDisposable
    where T : unmanaged
{
    private readonly nint targetFunctionAddr;
    private readonly RemoteProcess process;
    private MemoryAllocation functionWrapperAddr;
    private MemoryAllocation? argAddr;
    private static int memNum;

    public nint Address => targetFunctionAddr;

    public static RemoteFunction<T>? From(PatternScanResult result, RemoteProcess process)
    {
        if (!result.Found)
            return null;
        return new RemoteFunction<T>(result.Offset, process);
    }

    public RemoteFunction(nint targetFunctionAddr, RemoteProcess process)
    {
        this.targetFunctionAddr = targetFunctionAddr;
        this.process = process;
        Inject();
    }

    public void Execute(T arg)
    {
        nint param = 0;
        if (typeof(T) == typeof(nint))
            param = Unsafe.As<T, nint>(ref arg);
        else if (argAddr.HasValue)
        {
            var bytes = MemoryMarshal.CreateSpan(ref arg, 1).AsBytes();
            param = unchecked((nint)argAddr.Value.Address);
            process.Memory.WriteRaw(argAddr.Value.Address, bytes);
        }

        process.Execute(functionWrapperAddr.Address, param, wait: true);
    }

    [MemberNotNull(nameof(functionWrapperAddr))]
    private void Inject()
    {
        string asm;
        if (typeof(T) == typeof(nint))
        {
            asm = $"""
                mov rax,{targetFunctionAddr:X8}h
                jmp rax
            """;
        }
        else
        {
            // Unpack the pointer stored on the top of the stack
            // TODO: this only works so long as T contains no more than 4 non floating point arguments which are packed with an 8-byte alignment
            int size = Unsafe.SizeOf<T>();
            int numQWords = size / 8;
            StringBuilder sb = new();
            // sb.AppendLine("int3");
            sb.AppendLine("mov rax, qword [rcx]");
            if (numQWords > 1)
                sb.AppendLine("mov rdx, qword [rcx+8]");
            if (numQWords > 2)
                sb.AppendLine("mov r8, qword [rcx+16]");
            if (numQWords > 3)
                sb.AppendLine("mov r9, qword [rcx+24]");
            sb.AppendLine("mov rcx,rax");
            sb.AppendLine($"mov rax,{targetFunctionAddr:X8}h");
            sb.AppendLine("jmp rax");
            asm = sb.ToString();

            try
            {
                argAddr = process.Allocate(size);
            }
            catch
            {
                Log($"Couldn't allocate remote memory!", LogLevel.Error);
            }
        }
        functionWrapperAddr = default;
        try
        {
            functionWrapperAddr = process.Inject(asm);
        }
        catch (Exception ex)
        {
            Log($"Couldn't inject method! {ex}");
        }
    }

    public void Dispose()
    {
        if (functionWrapperAddr.Address != 0)
            process.Free(functionWrapperAddr);
        if (argAddr.HasValue && argAddr.Value.Address != 0)
            process.Free(argAddr.Value);
        functionWrapperAddr = default;
        argAddr = default;
    }
}

using Reloaded.Assembler;
using Reloaded.Memory;
using Reloaded.Memory.Structs;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Runtime.Versioning;
//using Reloaded.Hooks.Definitions.X86;
//using CallingConventions = Process.NET.Native.Types.CallingConventions;

namespace ColourbratorDesktop.MagicQ;

public partial class RemoteProcess : IDisposable
{
    private readonly Assembler assembler;
    private readonly ExternalMemory memory;
    private readonly Process process;

    public Process Process => process;
    public ExternalMemory Memory => memory;

    public RemoteProcess(Process process)
    {
        this.assembler = new();
        this.memory = new(process);
        this.process = process;
    }

    public MemoryAllocation Inject(string asm, nint baseAddress = 0)
    {
        asm = $"""
            use64
            org 0x{baseAddress.ToInt64():X8}
            {asm}
            """;
        var bytes = assembler.Assemble(asm);
        var res = memory.Allocate((nuint)bytes.LongLength);
        memory.WriteRaw(res.Address, bytes);
        return res;
    }

    public void Execute(nuint address, nint arg, bool wait = true)
    {
        var hThread = CreateRemoteThreadEx(process.Handle, 0, 0, address, arg, ThreadCreationFlags.None, 0, out _);
        if (hThread != 0 && wait)
            WaitForSingleObject(hThread);
    }

    public MemoryAllocation Allocate(int size) => memory.Allocate((nuint)size);
    public bool Free(MemoryAllocation allocation) => memory.Free(allocation);

    [LibraryImport("kernel32")]
    [SupportedOSPlatform("windows")]
    private static partial nint CreateRemoteThreadEx(nint hProcess, nint lpThreadAttributes,
        nint dwStackSize, nuint lpStartAddress, nint lpParameter, ThreadCreationFlags dwCreationFlags,
        nint lpAttributeList, out int lpThreadId);

    [LibraryImport("kernel32")]
    [SupportedOSPlatform("windows")]
    private static partial nint WaitForSingleObject(nint hObject);

    public void Dispose()
    {
        assembler.Dispose();
        process.Dispose();
    }

    private struct SECURITY_ATTRIBUTES
    {
        public int nLength;
        public nint lpSecurityDescriptor;
        public BOOL bInheritHandle;
    }

    private enum BOOL : int
    {
        False,
        True
    }

    [Flags]
    private enum ThreadCreationFlags
    {
        None,
        CREATE_SUSPENDED = 0x4,
        STACK_SIZE_PARAM_IS_A_RESERVATION = 0x10000
    }
}

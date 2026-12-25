using ColourbratorDesktop.Utilities;
using ColourbratorDesktop.ViewModels;
using Reloaded.Hooks;
using Reloaded.Memory.Extensions;
using Reloaded.Memory.Interfaces;
using System;
using System.Diagnostics;
using System.Linq;
using System.Runtime.InteropServices;
using static ColourbratorDesktop.ViewModels.MainViewModel;

namespace ColourbratorDesktop.MagicQ;

internal partial class MagicQDriver : IDisposable
{
    public event Action<MQConnectionStatus>? OnConnectionStatusChanged;
    public MQConnectionStatus ConnectionStatus => connectionStatus;
    public bool IsConnected => connectionStatus == MQConnectionStatus.Connected;
    public string MQCommandLineText => new(mqCommandLineText);

    private readonly string procName = "mqqt";

    private RemoteProcess? mqProcess;
    private MQConnectionStatus connectionStatus;
    private nuint mqKeyLightStateAddr;
    private nuint mqCommandLineStrAddr;
    private RemoteFunction<nint>? mqKeyFunction;
    private RemoteFunction<EncoderArgs>? mqEncoderFunction;
    private RemoteFunction<nint>? mqOpenLayoutFunction;
    private RemoteFunction<nint>? mqSetExecItemStateFunction;
    private RemoteFunction<nint>? mqGetExecItemStateFunction;
    private RemoteFunction<nint>? mqLampOnOffAllFunction;
    private RemoteFunction<nint>? mqResetAllHeadsFunction;
    private RemoteFunction<nint>? mqSetKeyLightStateFunction;
    private RemoteFunction<nint>? mqGetKeyLightStateFunction;

    private volatile bool isDisposing;
    private Thread? mqPollingThread;
    private readonly KeyLightState[] mqKeyLightStates;
    private readonly KeyLightState[] mqPrevKeyLightStates;
    private readonly char[] mqCommandLineText;

    public MagicQDriver()
    {
        mqKeyLightStates = new KeyLightState[256];
        mqPrevKeyLightStates = new KeyLightState[256];
        mqCommandLineText = new char[256];
    }

    public bool MagicQConnect()
    {
        try
        {
            ChangeConnectionStatus(MQConnectionStatus.Connecting);
            Log("Searching for MagicQ process...");
            Dispose();
            var procs = Process.GetProcessesByName(procName);
            if (procs.Length > 0)
            {
                mqProcess = new(procs[0]);

                if (procs.Length > 1)
                    Log($"More than one MagicQ process found! Connecting to pid: {mqProcess.Process.Id}", LogLevel.Warning);

                //asmFactory = new AssemblyFactory(mqProcess, new ReloadedAssembler());
                var sync = SynchronizationContext.Current;
                Task.Run(async () =>
                {
                    await FindHookAddresses();

                    mqPollingThread = new(PollMagicQ);
                    mqPollingThread.Start();

                    ChangeConnectionStatus(MQConnectionStatus.Connected);
                    Log("Connected to MagicQ instance!");
                });
            }
            else
            {
                throw new Exception("Couldn't find MagicQ process!");
            }
        }
        catch (Exception e)
        {
            ChangeConnectionStatus(MQConnectionStatus.Disconnected);
            Log($"Error while attaching to MagicQ: {e}", LogLevel.Error);
            return false;
        }

        return true;
    }

    public void Dispose()
    {
        ChangeConnectionStatus(MQConnectionStatus.Disconnected);
        isDisposing = true;
        mqPollingThread?.Join();
        mqProcess?.Dispose();
        isDisposing = false;
    }

    private void ChangeConnectionStatus(MQConnectionStatus status)
    {
        connectionStatus = MQConnectionStatus.Disconnected;
        OnConnectionStatusChanged?.Invoke(connectionStatus);
    }

    private async Task FindHookAddresses()
    {
        if (mqProcess == null)
            return;

        await Task.Run(() =>
        {
            var mainModule = mqProcess.Process.MainModule;
            var matcher = new Reloaded.Memory.Sigscan.Scanner(mqProcess.Process, mainModule);
            var results = matcher.FindPatterns([
                MagicQNativeMethods.PressMQKeySignature,
                MagicQNativeMethods.MQEncoderSignature,
                MagicQNativeMethods.OpenLayoutSignature,
                MagicQNativeMethods.SetExecItemStateSignature,
                MagicQNativeMethods.GetExecuteItemStateSignature,
                MagicQNativeMethods.LampOnOffAllSignature,
                MagicQNativeMethods.ResetAllHeadsSignature,
                MagicQNativeMethods.SetKeyLightStateSignature,
                MagicQNativeMethods.GetKeyLightStatesSignature]
            );
            var hooks = ReloadedHooks.Instance;

            int res = 0;
            mqKeyFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqEncoderFunction = RemoteFunction<EncoderArgs>.From(results[res++], mqProcess);
            mqOpenLayoutFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqSetExecItemStateFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqGetExecItemStateFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqLampOnOffAllFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqResetAllHeadsFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqSetKeyLightStateFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
            mqGetKeyLightStateFunction = RemoteFunction<nint>.From(results[res++], mqProcess);
        });

        // Correct for 1.9.7.3
        mqKeyLightStateAddr = unchecked((nuint)0x142550c20);// mqProcess.Memory.Read<nint>(mqGetKeyLightStateAddr + 35);
        mqCommandLineStrAddr = unchecked((nuint)0x14227363a);
    }

    private void PollMagicQ()
    {
        //using var buttonLightStatesPool = mqProcess.MemoryFactory.Allocate("buttonLightStatesPool", 0xff, MemoryProtectionFlags.ReadWrite);

        while (!isDisposing && mqProcess != null)
        {
            try
            {
                mqProcess.Memory.ReadRaw(mqKeyLightStateAddr, MemoryMarshal.AsBytes(mqKeyLightStates.AsSpanFast()));
                for (int i = 0; i < (int)MagicQCTRLButtonLight.__MaxVal; i++)
                {
                    var state = mqKeyLightStates[i];
                    if (state != mqPrevKeyLightStates[i])
                    {
                        mqPrevKeyLightStates[i] = state;
                        //OnKeyLightChange?.Invoke((MagicQCTRLButtonLight)i, state);
                    }
                }
                mqProcess.Memory.ReadRaw(mqCommandLineStrAddr, MemoryMarshal.AsBytes(mqCommandLineText.AsSpanFast()));
            }
            catch { }

            Thread.Sleep(50);
        }
    }

    /// <summary>
    /// Executes a MagicQ special function.
    /// </summary>
    /// <param name="function">the function to execute</param>
    public void ExecuteCommand(MagicQCTRLSpecialFunction function, int param = 0)
    {
        if (!IsConnected)
            return;

        switch (function)
        {
            case MagicQCTRLSpecialFunction.None: break;
            case MagicQCTRLSpecialFunction.SLampOnAll:
                LampOnOffAll(true);
                break;
            case MagicQCTRLSpecialFunction.SLampOffAll:
                LampOnOffAll(false);
                break;
            case MagicQCTRLSpecialFunction.SResetAll:
                ResetAllHeads();
                break;
            case MagicQCTRLSpecialFunction.SOpenLayout:
                OpenLayout(param);
                break;
            case MagicQCTRLSpecialFunction.SOpenLayout + 1:
            case MagicQCTRLSpecialFunction.SOpenLayout + 2:
            case MagicQCTRLSpecialFunction.SOpenLayout + 3:
            case MagicQCTRLSpecialFunction.SOpenLayout + 4:
            case MagicQCTRLSpecialFunction.SOpenLayout + 5:
            case MagicQCTRLSpecialFunction.SOpenLayout + 6:
            case MagicQCTRLSpecialFunction.SOpenLayout + 7:
            case MagicQCTRLSpecialFunction.SOpenLayout + 8:
            case MagicQCTRLSpecialFunction.SOpenLayout + 9:
            case MagicQCTRLSpecialFunction.SOpenLayout + 10:
                OpenLayout(function - MagicQCTRLSpecialFunction.SOpenLayout);
                break;
            case MagicQCTRLSpecialFunction.SSetKeyLight:
                // asmFactory?.Execute<int>(mqSetKeyLightStateAddr, CallingConventions.Cdecl, param, true);
                break;
            default:
                PressMQKey((int)function);
                break;
        }
    }

    /// <summary>
    /// Presses the given MagicQ key.
    /// </summary>
    /// <param name="keyId">the MagicQ keyID to press</param>
    public void PressMQKey(int keyId)
    {
        if (!IsConnected)
            return;

        mqKeyFunction?.Execute((nint)keyId);
    }

    /// <summary>
    /// Sends an encoder change message for given MagicQ encoder.
    /// </summary>
    /// <param name="encoder">the encoder to turn</param>
    /// <param name="delta">how much to rotate the encoder by</param>
    public void TurnEncoder(MagicQCTRLEncoderType encoder, int delta)
    {
        if (!IsConnected)
            return;

        mqEncoderFunction?.Execute(new((ushort)encoder, delta));
    }

    [StructLayout(LayoutKind.Explicit, Size = 16)]
    private readonly struct EncoderArgs(ushort encoder, int delta)
    {
        [FieldOffset(0x0)] public readonly ushort encoder = encoder;
        [FieldOffset(0x8)] public readonly int delta = delta;
    }

    /// <summary>
    /// Opens the chosen layout in MagicQ
    /// </summary>
    /// <param name="layoutId">the layout number to open</param>
    public void OpenLayout(int layoutId)
    {
        if (!IsConnected)
            return;

        mqOpenLayoutFunction?.Execute(layoutId);
    }

    /// <summary>
    /// Sets the state of a given execute item
    /// </summary>
    /// <param name="execPage">the page of the execute item</param>
    /// <param name="execItem">the index of the execute item</param>
    /// <param name="state">the state to set the execute item to</param>
    public void SetExecItemState(ushort execPage, uint execItem, ExecuteItemCommand state)
    {
        if (!IsConnected)
            return;

        //var s = GetExecItemState(execPage, execItem, out ExecuteItemState execItemState, out string name);
        //Log($"Exec item state for {execPage}/{execItem} = {s}; \n\tstate = {execItemState}; \n\tname = {name}");

        return;
        // asmFactory?.Execute(mqSetExecItemStateAddr, CallingConventions.Cdecl, execPage, execItem, (int)state);
    }

    public int GetExecItemState(ushort execPage, uint execItem, out ExecuteItemState execItemState, out string name, int mode = 0x1b)
    {
        if (true || !IsConnected || mqProcess == null)
        {
            name = string.Empty;
            execItemState = default;
            return 0;
        }

        using var resBuff = mqProcess.Memory.AllocateDisposable(0x23);
        using var nameBuff = mqProcess.Memory.AllocateDisposable(0x10);

        var ret = 0;//asmFactory?.Execute<int>(mqGetExecItemStateFunction.Address, CallingConventions.Cdecl, mode, execPage, execItem, resBuff.BaseAddress, nameBuff.BaseAddress) ?? 0;

        //execItemState = resBuff.Read<ExecuteItemState>(0);
        //name = Encoding.UTF8.GetString(nameBuff.Read(0, nameBuff.Size));

        return ret;
    }

    public void LampOnOffAll(bool state)
    {
        if (!IsConnected)
            return;

        mqLampOnOffAllFunction?.Execute(state ? 1 : 0);
        // asmFactory?.Execute(mqLampOnOffAllAddr, CallingConventions.Cdecl, state ? 1 : 0);
    }

    public void ResetAllHeads()
    {
        if (!IsConnected)
            return;

        mqResetAllHeadsFunction?.Execute(0);
        // asmFactory?.Execute(mqResetAllHeadsAddr, CallingConventions.Cdecl);
    }
}

public enum MQConnectionStatus
{
    Disconnected,
    Connecting,
    Connected
}

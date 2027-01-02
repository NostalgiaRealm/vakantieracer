// SPDX-License-Identifier: GPL-3.0-or-later
// The menu's log. The original writes MenuTrace.log only when debug.ini asks for it; here it says nothing.
unit CoolBug;

interface

type
  TDebugFlag = (dfResetIndent, dfNoIndent);
  TDebugFlags = set of TDebugFlag;
  TDebug = class
    procedure Deactivate;
    procedure WriteString(AStr: string);
    procedure InProc(AName: string; Flags: TDebugFlags; Args: array of JSValue); overload;
    procedure InProc(AName: string; Flags: TDebugFlags); overload;
    procedure ExitProc;
    procedure ClearFile;
  end;

var
  Debug: TDebug;

implementation

procedure TDebug.Deactivate; begin end;
procedure TDebug.WriteString(AStr: string); begin end;
procedure TDebug.InProc(AName: string; Flags: TDebugFlags; Args: array of JSValue); begin end;
procedure TDebug.InProc(AName: string; Flags: TDebugFlags); begin end;
procedure TDebug.ExitProc; begin end;
procedure TDebug.ClearFile; begin end;

initialization
  Debug := TDebug.Create;
end.

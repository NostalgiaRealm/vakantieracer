// SPDX-License-Identifier: GPL-3.0-or-later
unit DirectSound;

interface

uses
  Vcl;

var
  SoundAvailable: Boolean = False;

procedure InitDirectSound(Control: TWinControl);
procedure FreeDirectSound;
procedure FillWaveBuffer(Wave: TDaviWave; Buffer: IDirectSoundBuffer);

implementation

procedure InitDirectSound(Control: TWinControl);
begin
  SoundAvailable := True;
end;

procedure FreeDirectSound;
begin
end;

procedure FillWaveBuffer(Wave: TDaviWave; Buffer: IDirectSoundBuffer);
begin
end;

end.

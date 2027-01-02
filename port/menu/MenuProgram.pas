// SPDX-License-Identifier: GPL-3.0-or-later
// Menu.dpr without the parts for the video card. Each start of the menu runs all of this anew, as in the original,
// where VRacer.exe starts Menu.exe again after every race.
program MenuProgram;

uses
  Vcl, MenuStrings, MenuData, MainForm, FormPlayerName;

type
  TFinish = class
    procedure Finish(Sender: TObject);
    procedure Save(Sender: TObject);
  end;

procedure TFinish.Finish(Sender: TObject);
begin
  Data.DataDestroy(nil);
end;

{ What the original saves when it ends, for a page that is closed. }
procedure TFinish.Save(Sender: TObject);
var
  PrevState, LastMusic: Integer;
begin
  if Data.Player = nil then
    Exit;
  PrevState := Data.MenuIni.PrevState;
  LastMusic := Data.MenuIni.LastMusic;
  Data.MenuIni.SaveToFile(Data.Path + 'menu.ini');
  Data.MenuIni.PrevState := PrevState;
  Data.MenuIni.LastMusic := LastMusic;
  Data.SavePlayer;
end;

begin
  Language := laDutch;
  Application.Title := 'Vakantie Racer Menu';
  OnFinish := @TFinish.Create.Finish;
  OnSave := @TFinish.Create.Save;
  Data := TData.Create(Application);
  Data.DataCreate(nil);
  frmMain := TfrmMain.Create(Application);
  Application.MainForm := frmMain;
  frmPlayerName := TfrmPlayerName.Create(Application);
  frmMain.Visible := True;
end.

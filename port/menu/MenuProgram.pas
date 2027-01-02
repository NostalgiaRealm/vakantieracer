// SPDX-License-Identifier: GPL-3.0-or-later
// Menu.dpr without the parts for the video card. Each start of the menu runs all of this anew, as in the original,
// where VRacer.exe starts Menu.exe again after every race.
program MenuProgram;

uses
  Vcl, MenuStrings, MenuData, MainForm, FormPlayerName;

type
  TFinish = class
    procedure Finish(Sender: TObject);
  end;

procedure TFinish.Finish(Sender: TObject);
begin
  Data.DataDestroy(nil);
end;

begin
  Language := laDutch;
  Application.Title := 'Vakantie Racer Menu';
  OnFinish := @TFinish.Create.Finish;
  Data := TData.Create(Application);
  Data.DataCreate(nil);
  frmMain := TfrmMain.Create(Application);
  Application.MainForm := frmMain;
  frmPlayerName := TfrmPlayerName.Create(Application);
  frmMain.Visible := True;
end.

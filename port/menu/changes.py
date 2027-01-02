# The lines of src/menu that pas2js or a web page needs different. Read by tools/build-menu.py.
OWN = {'CoolBug', 'DirectSound'}

CHANGES = {
    'BaseData': [
        ('TDataName = string[32];', 'TDataName = string;'),
        ('procedure TDataStream.ReadInteger(var Value: Integer);\nbegin\n  ReadBuffer(Value, SizeOf(Value));',
         'procedure TDataStream.ReadInteger(var Value: Integer);\nbegin\n  Value := GetInteger;'),
        ('procedure TDataStream.ReadName(var Value: TDataName);\nbegin\n  ReadBuffer(Value, SizeOf(Value));',
         'procedure TDataStream.ReadName(var Value: TDataName);\nbegin\n  Value := GetName;'),
        ('procedure TDataStream.ReadBoolean(var Value: Boolean);\nbegin\n  ReadBuffer(Value, SizeOf(Value));',
         'procedure TDataStream.ReadBoolean(var Value: Boolean);\nbegin\n  Value := GetBoolean;'),
        ('procedure TDataStream.WriteInteger(Value: Integer);\nbegin\n  WriteBuffer(Value, SizeOf(Value));',
         'procedure TDataStream.WriteInteger(Value: Integer);\nbegin\n  PutInteger(Value);'),
        ('procedure TDataStream.WriteName(const Value: TDataName);\nbegin\n  WriteBuffer(Value, SizeOf(Value));',
         'procedure TDataStream.WriteName(const Value: TDataName);\nbegin\n  PutName(Value);'),
        ('procedure TDataStream.WriteBoolean(Value: Boolean);\nbegin\n  WriteBuffer(Value, SizeOf(Value));',
         'procedure TDataStream.WriteBoolean(Value: Boolean);\nbegin\n  PutBoolean(Value);'),
        ('FItems.Add(Pointer(Value))', 'FItems.Add(Value)'),
        ('  Result := FItems[Index];', '  Result := TDataObject(FItems[Index]);'),
    ],
    'SingletonForm': [
        ('Info := Singletons[I];', 'Info := TSingletonInfo(Singletons[I]);'),
    ],
    'DataGameIni': [
        ('  for I := 1 to FRacers.Count - 1 do\n    FreeMem(FRacers[I]);\n', ''),
        ('Result := FRacers[Index];', 'Result := TOtherRacer(FRacers[Index]);'),
    ],
    'DataSettings': [('PGUID', 'TObject')],
    'MenuUtils': [
        ('function GuidToText(Guid: PGUID): string;', 'function GuidToText(Guid: TObject): string;'),
        ("""  if Guid <> nil then
    Result := Format('%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d', [Guid.D1, Guid.D2, Guid.D3, Guid.D4[0], Guid.D4[1],
      Guid.D4[2], Guid.D4[3], Guid.D4[4], Guid.D4[5], Guid.D4[6], Guid.D4[7]])
  else
    Result""", '  Result'),
        ("""  Attributes := FileGetAttr(FileName);
  if Attributes = -1 then
    Result := False
  else if Attributes and faReadOnly = faReadOnly then
  begin
    Attributes := Attributes and not faReadOnly;
    Result := FileSetAttr(FileName, Attributes) = 0;
  end
  else
    Result := True;""", '  Result := FileExists(FileName);'),
        ('var\n  Attributes: Integer;\n', ''),
    ],
    'MenuSoundUtils': [
        # Some of the numbered lines are not on the disc (rac2s0, rac4s0, rac3f0), and the original then stays silent.
        ('  Number: Integer;\n  FileName: string;\nbegin\n  Number := Round', '  Number, Tries: Integer;\n  FileName: string;\nbegin\n  Number := Round'),
        ('  Number := Round(Random(Count));\n  FileName := Name + IntToStr(Number);\n',
         '''  Number := Round(Random(Count));
  for Tries := 1 to Count do
    if not FileExists(Data.Path + Name + IntToStr(Number) + '.WAV') then
      Number := (Number + 1) mod Count;
  FileName := Name + IntToStr(Number);
'''),
        ('Sound := Data.SoundBuffers[I];', 'Sound := TDaviSoundBuffer(Data.SoundBuffers[I]);'),
    ],
    'MenuData': [
        ('SysUtils.DeleteFile(', 'DeleteFile('),
        ('Result := FRankResults[Index];', 'Result := TRankResults(FRankResults[Index]);'),
        ('function CompareTimes(Item1, Item2: Pointer): Integer;', 'function CompareTimes(Item1, Item2: JSValue): Integer;'),
        ('FRankResults.Sort(CompareTimes);', 'FRankResults.Sort(@CompareTimes);'),
        # without a player (the game is closed at its first question) there is nothing to write for the race
        ('  FPlayer.WriteToInis;', '  if FPlayer <> nil then\n    FPlayer.WriteToInis;'),
    ],
    'DaviGraphicDefinition': [
        ('FRegion: HRGN;', 'FRegion: TDIB;'),
        ('property Region: HRGN read FRegion;', 'property Region: TDIB read FRegion;'),
        ('  FRegion := 0;\n', '  FRegion := nil;\n'),
        ("""  if FRegion <> 0 then
  begin
    DeleteObject(FRegion);
    FRegion := nil;
  end;
  FControls.Free;""", '  FControls.Free;'),
        ("""  if FRegion <> 0 then
  begin
    DeleteObject(FRegion);
    FRegion := nil;
  end;
  Graphic""", '  FRegion := nil;\n  Graphic'),
        ('FRegion := CreateRegion(Graphic, clBlack);', 'FRegion := Graphic;'),
    ],
    'DaviGraphicButton': [
        ('  ControlStyle := ControlStyle - [csOpaque];\n', ''),
        ('FRegion: HRGN;', 'FRegion: TDIB;'),
        ('    FOldShowHint: TShowHintEvent;\n', ''),
        ('  FRegion := 0;\n', '  FRegion := nil;\n'),
        ('  DrawItem(Message.DrawItemStruct^);', """  Item.itemState := Message.ItemState;
  Item.hDC := Message.DC;
  DrawItem(Item);"""),
        ('procedure TDaviGraphicButton.CNDrawItem(var Message: TWMDrawItem);\nbegin',
         'procedure TDaviGraphicButton.CNDrawItem(var Message: TWMDrawItem);\nvar\n  Item: TDrawItemStruct;\nbegin'),
        ('  FOldShowHint := Application.OnShowHint;\n  Application.OnShowHint := DoShowHint;\n', ''),
        ('  Application.OnShowHint := FOldShowHint;\n  FOldShowHint := nil;\n', ''),
        ('  Perform(WM_LBUTTONDOWN, Message.Keys, Longint(Message.Pos));', ''),
        ('TWMLButtonDblClk', 'TMessage'),
        ('    DrawFrameControl(FCanvas.Handle, R, DFC_BUTTON, DFCS_BUTTONPUSH);\n', ''),
        ('FCanvas.Handle := 0;', 'FCanvas.Handle := nil;'),
        ('PChar(Caption)', 'Caption'),
        ("""  if HandleAllocated and not (csDesigning in ComponentState) then
  begin
    FRegion := nil;
    if FDefinition.Region <> 0 then
    begin
      FRegion := CreateRectRgn(0, 0, 1, 1);
      CombineRgn(FRegion, FDefinition.Region, 0, RGN_COPY);
    end;
    if not (csDesigning in ComponentState) then
      SetWindowRgn(Handle, FRegion, True);
  end;
""", '  FRegion := FDefinition.Region;\n'),
    ],
    'DaviGraphicCheckBox': [
        ('    DrawFrameControl(FCanvas.Handle, R, DFC_BUTTON, DFCS_BUTTONCHECK)', '    Exit'),
        ('FCanvas.Handle := 0;', 'FCanvas.Handle := nil;'),
        ('PChar(Caption)', 'Caption'),
    ],
    'DaviGraphicRadioButton': [
        ('    DrawFrameControl(FCanvas.Handle, R, DFC_BUTTON, DFCS_BUTTONRADIO)', '    Exit'),
        ('FCanvas.Handle := 0;', 'FCanvas.Handle := nil;'),
        ('PChar(Caption)', 'Caption'),
    ],
    'DaviGraphicGrid': [
        ('PChar(Text)', 'Text'),
        ('Pointer(DefaultColWidth)', 'DefaultColWidth'),
        ('Pointer(Value)', 'Value'),
        ('  if RectVisible(Canvas.Handle, Rect) then', '  if True then'),
        ('  InvalidateRect(Parent.Handle, @Rect, False);', '  Invalidate;'),
    ],
    'FormDialog': [
        # waits for the answer of the player
        ('Options: TDialogOptions): TModalResult;', 'Options: TDialogOptions): TModalResult; async;'),
        ('Result := Dialog.ShowModal;', 'Result := await(Dialog.ShowModal);'),
        ('    procedure WMNCHitTest(var Message: TWMNCHitTest); message WM_NCHITTEST;\n', ''),
        ('procedure TfrmMenuDialog.WMNCHitTest(var Message: TWMNCHitTest);\nbegin\n  Message.Result := HTCAPTION;\nend;\n', ''),
    ],
    'FormGarage': [
        ('    procedure btnOkClick(Sender: TObject);', '    procedure btnOkClick(Sender: TObject); async;'),
        ('if StartInfo.ShowModal = mrOk then', 'if await(StartInfo.ShowModal) = mrOk then'),
    ],
    'FormQuickRace': [
        ('    procedure btnOkClick(Sender: TObject);', '    procedure btnOkClick(Sender: TObject); async;'),
        ('    procedure ShowFerrari;', '    procedure ShowFerrari; async;'),
        ('Form.ShowModal;', 'await(Form.ShowModal);'),
    ],
    'FormOptions': [
        ('    procedure btnControlsClick(Sender: TObject);', '    procedure btnControlsClick(Sender: TObject); async;'),
        ('KeySettings.ShowModal;', 'await(KeySettings.ShowModal);'),
        ('JoystickSettings.ShowModal;', 'await(JoystickSettings.ShowModal);'),
        ('WheelSettings.ShowModal;', 'await(WheelSettings.ShowModal);'),
        ('var\n  DisplaySettings: TfrmDisplaySettings;\n', ''),
        ("""  DisplaySettings := TfrmDisplaySettings.Create(nil);
  DisplaySettings.Settings := FSettings;
  if DisplaySettings.ShowModal = mrOk then
    CopySettingsToControls;
  DisplaySettings.Free;
""", '  Host.settings;\n'),
    ],
    'FormResults': [
        ('    procedure AskRecordName(Sender: TObject);', '    procedure AskRecordName(Sender: TObject); async;'),
        ('frmPlayerName.ShowModal;', 'await(frmPlayerName.ShowModal);'),
    ],
    'FormPlayer': [
        ('    procedure AddNewPlayer;', '    procedure AddNewPlayer; async;'),
        ('  frmMain.AskForNewPlayer;', '  await(frmMain.AskForNewPlayer);'),
        ('    procedure btn1Click(Sender: TObject);', '    procedure btn1Click(Sender: TObject); async;'),
        ('    AddNewPlayer\n', '    await(AddNewPlayer)\n'),
        ('    procedure btnDeletePlayerClick(Sender: TObject);', '    procedure btnDeletePlayerClick(Sender: TObject); async;'),
        ("if ShowMenuDialog(Format(Strings[4], [Data.Player.Name]), '', YesNoButtons, []) = mrYes then",
         "if await(ShowMenuDialog(Format(Strings[4], [Data.Player.Name]), '', YesNoButtons, [])) = mrYes then"),
        ('CopyFile(PChar(SearchRec.Name), PChar(Data.Path + \'b\' + SearchRec.Name), True);',
         "CopyFile(SearchRec.Name, Data.Path + 'b' + SearchRec.Name, True);"),
    ],
    'MainForm': [
        ("""  FProgman := FindWindow(ProgmanClass, nil);
  FTaskBar := FindWindow(TaskBarClass, nil);
  ShowWindow(FProgman, SW_HIDE);
  ShowWindow(FTaskBar, SW_HIDE);
""", ''),
        ('  ShowWindow(FProgman, SW_RESTORE);\n  ShowWindow(FTaskBar, SW_RESTORE);\n', ''),
        ("const\n  ProgmanClass: PChar = 'Progman';\n  TaskBarClass: PChar = 'Shell_TrayWnd';\n", ''),
        ('    FProgman: HWND;\n    FTaskBar: HWND;\n', ''),
        ('  Height := GetSystemMetrics(SM_CYSCREEN);\n', ''),
        ('  Update;\n', ''),
        # the disc is always there
        ('  AskForCd;\n  case', '  case'),
        ('    procedure BackFromIntro;', '    procedure BackFromIntro; async;'),
        ('    procedure AskForNewPlayer;', '    procedure AskForNewPlayer; async;'),
        ('      AskForNewPlayer;\n    end\n  else\n    AskForNewPlayer;',
         '      await(AskForNewPlayer);\n    end\n  else\n    await(AskForNewPlayer);'),
        ('    frmPlayerName.ShowModal;', '    await(frmPlayerName.ShowModal);'),
        # a new player types a name; the original had 'Speler' ready
        ('frmPlayerName.txtPlayerName.Text := Strings[8];', "frmPlayerName.txtPlayerName.Text := '';"),
    ],
    'DaviImage': [
        ('  if FTransparent or not EqualRect(GetDrawRect, ClientRect) then\n    ControlStyle := ControlStyle - [csOpaque]\n  else\n    ControlStyle := ControlStyle + [csOpaque];\n', ''),
        ('  if csDesigning in ComponentState then\n    Canvas.DrawFocusRect(ClientRect);\n', ''),
    ],
    # MenuProgram.Save puts these back: saving moves them on, and here it happens more often than at the end
    'DataMenu': [('property PrevState: Integer read FPrevState;', 'property PrevState: Integer read FPrevState write FPrevState;\n    property LastMusic: Integer read FLastMusic write FLastMusic;')],
    # a name of only spaces is none
    'FormPlayerName': [('  DirectSound, MenuData', '  SysUtils, DirectSound, MenuData'), ("btnOk.Enabled := txtPlayerName.Text <> '';", "btnOk.Enabled := Trim(txtPlayerName.Text) <> '';")],
}

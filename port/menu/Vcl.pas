// SPDX-License-Identifier: GPL-3.0-or-later
// The part of Delphi 5's libraries that Menu.exe uses, for pas2js: forms and controls on one canvas, pictures, ini
// files, files in memory, sound and film through the page. The units of the game are compiled against this one.
//
// The page gives an object Host (see port/web/menu.js). Nothing here waits: a modal form is a promise.
unit Vcl;

{$mode delphi}{$modeswitch externalclass}

interface

uses
  JS, Web, Math, Types, SysUtils, Classes, TypInfo;

const
  WM_USER = $400;
  WM_TIMER = $113;
  WM_GETDLGCODE = $87;
  WM_LBUTTONDOWN = $201;
  WM_LBUTTONDBLCLK = $203;
  CM_MOUSEENTER = $B013;
  CM_MOUSELEAVE = $B014;
  CM_ENABLEDCHANGED = $B00C;
  CM_FONTCHANGED = $B00D;
  CN_DRAWITEM = $BC2B;
  DLGC_WANTARROWS = 1;
  DLGC_WANTALLKEYS = 4;
  ODS_SELECTED = 1;
  ODS_FOCUS = 16;
  DT_TOP = 0;
  DT_LEFT = 0;
  DT_CENTER = 1;
  DT_RIGHT = 2;
  DT_VCENTER = 4;
  DT_BOTTOM = 8;
  DT_WORDBREAK = 16;
  DT_SINGLELINE = 32;
  DT_EXTERNALLEADING = $200;
  VK_TAB = 9; VK_RETURN = 13; VK_ESCAPE = 27; VK_SPACE = 32; VK_PRIOR = 33; VK_NEXT = 34; VK_END = 35;
  VK_HOME = 36; VK_LEFT = 37; VK_UP = 38; VK_RIGHT = 39; VK_DOWN = 40;
  mrNone = 0; mrOk = 1; mrCancel = 2; mrAbort = 3; mrRetry = 4; mrIgnore = 5; mrYes = 6; mrNo = 7;
  clBlack = $000000; clYellow = $00FFFF; clRed = $0000FF; clGray = $808080; clGreen = $008000; clBlue = $FF0000; clSilver = $C0C0C0; clWhite = $FFFFFF;
  clWindowText = Integer($80000008); clBtnFace = Integer($8000000F); clWindow = Integer($80000005);
  clDefault = $20000000;
  DSBPLAY_LOOPING = 1;
  DSBSTATUS_PLAYING = 1;
  fmCreate = $FFFF;
  fmOpenRead = 0;
  faAnyFile = $3F;

type
  TColor = Integer;
  TColorRef = Integer;
  UINT = LongWord;
  TContext = TJSCanvasRenderingContext2D;
  HDC = TContext;
  TModalResult = Integer;
  TAlign = (alNone, alTop, alBottom, alLeft, alRight, alClient);
  TAlignment = (taLeftJustify, taRightJustify, taCenter);
  TTextLayout = (tlTop, tlCenter, tlBottom);
  TFontStyle = (fsBold, fsItalic, fsUnderline, fsStrikeOut);
  TFontStyles = set of TFontStyle;
  TBrushStyle = (bsSolid, bsClear);
  TPosition = (poDesigned, poDefault, poDefaultPosOnly, poDefaultSizeOnly, poScreenCenter);
  TCloseAction = (caNone, caHide, caFree, caMinimize);
  TMouseButton = (mbLeft, mbRight, mbMiddle);
  TStorageLocation = (SL_INTERNAL, SL_EXTERNAL);
  TMPMode = (mpNotReady, mpStopped, mpPlaying, mpOpen);

  TControl = class;
  TWinControl = class;
  TForm = class;

  { Every message has the same shape; the names are those of Delphi's different records. }
  TMessage = record
    Msg: Integer;
    WParam: NativeInt;
    LParam: NativeInt;
    Result: Integer;
    TimerID: Integer;
    ItemState: Integer;
    DC: HDC;
  end;
  TWMTimer = TMessage;
  TWMGetDlgCode = TMessage;
  TWMDrawItem = TMessage;
  TDrawItemStruct = record
    itemState: Integer;
    hDC: TContext;
  end;

  TMouseEvent = procedure(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer) of object;
  TKeyEvent = procedure(Sender: TObject; var Key: Word; Shift: TShiftState) of object;
  TCloseEvent = procedure(Sender: TObject; var Action: TCloseAction) of object;

  { What the page does. Names of files have no folder and are in lower case. }
  THostSound = class external name 'Object' (TJSObject)
    function playing: Boolean;
    procedure play(Loop: Boolean);
    procedure stop;
    procedure volume(HundredthsOfDecibel: Integer);
  end;
  THostFilm = class external name 'Object' (TJSObject)
    procedure play;
    procedure stop;
    procedure close;
    procedure draw(Context: HDC; X, Y, W, H: Double);
  end;
  THost = class external name 'Object' (TJSObject)
    forms: TJSObject;
    firstTime: Boolean;
    function asset(Name: string): TJSUint8Array;
    function read(Name: string): TJSUint8Array; // null when there is no such file
    function has(Name: string): Boolean;
    procedure write(Name: string; Bytes: TJSUint8Array);
    procedure remove(Name: string);
    function list: TStringDynArray;
    function sound(Bytes: TJSUint8Array): THostSound;
    function film(Name: string): THostFilm;
    procedure font(Name: string; Bytes: TJSUint8Array);
    procedure invalidate;
    procedure edit(Control: TObject); // nil: no text field any more
    procedure settings;
    procedure help(Topic: Integer);
    procedure message(Text: string);
    procedure error(E: JSValue);
    procedure exit;
  end;

  TFont = class(TPersistent)
  private
    FName: string;
    FHeight: Integer;
    FColor: TColor;
    FStyle: TFontStyles;
    FOnChange: TNotifyEvent;
    procedure Changed;
    procedure SetName(Value: string);
    procedure SetHeight(Value: Integer);
    procedure SetColor(Value: TColor);
    procedure SetStyle(Value: TFontStyles);
    function GetSize: Integer;
    procedure SetSize(Value: Integer);
  public
    constructor Create; reintroduce;
    procedure Assign(Source: TPersistent); override;
    function CSS: string;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  published
    property Name: string read FName write SetName;
    property Height: Integer read FHeight write SetHeight;
    property Size: Integer read GetSize write SetSize stored False;
    property Color: TColor read FColor write SetColor;
    property Style: TFontStyles read FStyle write SetStyle;
  end;

  TBrush = class
  public
    Color: TColor;
    Style: TBrushStyle;
  end;

  TPen = class
  public
    Color: TColor;
  end;

  TGraphic = class;

  TCanvas = class
  private
    FContext: HDC;
    FFont: TFont;
    FBrush: TBrush;
    FPen: TPen;
    FX, FY: Integer;
    FOnDraw: TNotifyEvent;
    procedure SetFont(Value: TFont);
    function GetHandle: HDC;
    procedure Drawn;
  public
    constructor Create;
    procedure Draw(X, Y: Integer; Graphic: TGraphic);
    procedure StretchDraw(const R: TRect; Graphic: TGraphic);
    procedure CopyRect(const Dest: TRect; Source: TCanvas; const From: TRect);
    procedure FillRect(const R: TRect);
    procedure FrameRect(const R: TRect);
    procedure MoveTo(X, Y: Integer);
    procedure LineTo(X, Y: Integer);
    property Handle: HDC read GetHandle write FContext;
    property Font: TFont read FFont write SetFont;
    property Brush: TBrush read FBrush;
    property Pen: TPen read FPen;
  end;

  { A bitmap, which is also the game's DIB. }
  TGraphic = class(TPersistent)
  private
    FPixels: TJSHTMLCanvasElement;
    FKeyed: TJSHTMLCanvasElement; // the same without the transparent colour
    FCanvas: TCanvas;
    FWidth: Integer;
    FHeight: Integer;
    FTransparent: Boolean;
    FTransparentColor: TColor;
    FOnChange: TNotifyEvent;
    procedure Resize(AWidth, AHeight: Integer);
    procedure SetWidth(Value: Integer);
    procedure SetHeight(Value: Integer);
    procedure SetTransparent(Value: Boolean);
    procedure SetTransparentColor(Value: TColor);
    function GetCanvas: TCanvas;
    procedure CanvasDrawn(Sender: TObject);
    procedure Changed;
    function Source: TJSHTMLCanvasElement;
    procedure LoadFromBytes(Bytes: TJSUint8Array);
  public
    BitCount: Integer;
    constructor Create; reintroduce; virtual;
    procedure Assign(Source: TPersistent); override;
    procedure LoadFromFile(FileName: string);
    procedure Clear;
    function Empty: Boolean;
    function Opaque(X, Y: Integer): Boolean;
    property Canvas: TCanvas read GetCanvas;
    property Width: Integer read FWidth write SetWidth;
    property Height: Integer read FHeight write SetHeight;
    property Transparent: Boolean read FTransparent write SetTransparent;
    property TransparentColor: TColor read FTransparentColor write SetTransparentColor;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;
  TBitmap = class(TGraphic);
  TDIB = class(TGraphic);

  TDaviLinkedDIB = class(TPersistent)
  private
    FFilename: string;
    FStorage: TStorageLocation;
    FDIB: TDIB;
    procedure SetFilename(Value: string);
  public
    constructor Create(AOwner: TComponent); reintroduce;
    procedure Assign(Source: TPersistent); override;
    property DIB: TDIB read FDIB;
  published
    property Storage: TStorageLocation read FStorage write FStorage;
    property Filename: string read FFilename write SetFilename;
  end;

  TPicture = class(TPersistent)
  private
    FBitmap: TBitmap;
    procedure SetBitmap(Value: TBitmap);
  public
    constructor Create; reintroduce;
    procedure Assign(Source: TPersistent); override;
    procedure LoadFromFile(FileName: string);
    property Bitmap: TBitmap read FBitmap write SetBitmap;
  end;

  TControl = class(TComponent)
  private
    FLeft, FTop, FWidth, FHeight: Integer;
    FVisible: Boolean;
    FEnabled: Boolean;
    FParent: TWinControl;
    FFont: TFont;
    FColor: TColor;
    FText: string;
    FHint: string;
    FAlign: TAlign;
    FOnClick: TNotifyEvent;
    FOnMouseDown: TMouseEvent;
    procedure SetLeft(Value: Integer);
    procedure SetTop(Value: Integer);
    procedure SetWidth(Value: Integer);
    procedure SetHeight(Value: Integer);
    procedure SetVisible(Value: Boolean);
    procedure SetEnabled(Value: Boolean);
    procedure SetFont(Value: TFont);
    procedure SetColor(Value: TColor);
    procedure SetAlign(Value: TAlign);
    procedure FontChanged(Sender: TObject);
  protected
    procedure SetParent(Value: TWinControl); virtual;
    procedure SetText(Value: string); virtual;
    procedure VisibleChanging; virtual;
    procedure MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); virtual;
    procedure MouseMove(Shift: TShiftState; X, Y: Integer); virtual;
    procedure MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); virtual;
    function Hit(X, Y: Integer): Boolean; virtual;
    procedure PaintTo(Context: HDC); virtual;
    function GetClientRect: TRect;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure SetBounds(ALeft, ATop, AWidth, AHeight: Integer); virtual;
    function BoundsRect: TRect;
    function Origin: TPoint;
    function ScreenToClient(const P: TPoint): TPoint;
    function Showing: Boolean;
    procedure Perform(Msg: Integer; WParam, LParam: NativeInt);
    procedure Invalidate; virtual;
    procedure Click; virtual;
    procedure Show;
    procedure Hide;
    procedure BringToFront;
    property ClientRect: TRect read GetClientRect;
    property Parent: TWinControl read FParent write SetParent;
    property Text: string read FText write SetText;
  published
    property Left: Integer read FLeft write SetLeft;
    property Top: Integer read FTop write SetTop;
    property Width: Integer read FWidth write SetWidth;
    property Height: Integer read FHeight write SetHeight;
    property ClientWidth: Integer read FWidth write SetWidth;
    property ClientHeight: Integer read FHeight write SetHeight;
    property Visible: Boolean read FVisible write SetVisible;
    property Enabled: Boolean read FEnabled write SetEnabled;
    property Font: TFont read FFont write SetFont;
    property Color: TColor read FColor write SetColor;
    property Caption: string read FText write SetText;
    property Hint: string read FHint write FHint;
    property Align: TAlign read FAlign write SetAlign;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
  end;

  TGraphicControl = class(TControl)
  private
    FCanvas: TCanvas;
  protected
    procedure Paint; virtual;
    procedure PaintTo(Context: HDC); override;
  public
    constructor Create(AOwner: TComponent); override;
    property Canvas: TCanvas read FCanvas;
  end;

  TWinControl = class(TControl)
  private
    FControls: TList;
    FTabOrder: Integer;
    FTabStop: Boolean;
    FOnEnter: TNotifyEvent;
    FOnExit: TNotifyEvent;
    function GetControl(Index: Integer): TControl;
    function GetHandle: TWinControl;
  protected
    procedure PaintTo(Context: HDC); override;
    procedure PaintSelf(Context: HDC); virtual;
    procedure KeyDown(var Key: Word; Shift: TShiftState); virtual;
    procedure KeyUp(Key: Word); virtual;
    procedure FocusChanged(Focused: Boolean); virtual;
    function WantsArrows: Boolean;
    function WantsAllKeys: Boolean;
  public
    MouseCapture: Boolean;
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure SetFocus; virtual;
    function Focused: Boolean;
    function ControlCount: Integer;
    property Controls[Index: Integer]: TControl read GetControl;
    property Handle: TWinControl read GetHandle;
  published
    property TabOrder: Integer read FTabOrder write FTabOrder;
    property TabStop: Boolean read FTabStop write FTabStop;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
  end;
  TCustomControl = class(TWinControl)
  private
    FCanvas: TCanvas;
  protected
    procedure Paint; virtual;
    procedure PaintSelf(Context: HDC); override;
  public
    constructor Create(AOwner: TComponent); override;
    property Canvas: TCanvas read FCanvas;
  end;
  TTransparentControl = class(TWinControl);
  TDaviContextHelp = class(TWinControl);
  TPanel = class(TWinControl)
  protected
    procedure PaintSelf(Context: HDC); override;
  end;

  TButtonControl = class(TWinControl)
  protected
    function GetChecked: Boolean; virtual;
    procedure SetChecked(Value: Boolean); virtual;
  published
    property Checked: Boolean read GetChecked write SetChecked;
  end;

  TButton = class(TButtonControl)
  private
    FPressed: Boolean;
    FDefault: Boolean;
    FCancel: Boolean;
    FModalResult: TModalResult;
  protected
    procedure PaintSelf(Context: HDC); override;
    procedure SetButtonStyle(ADefault: Boolean); virtual;
    procedure MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); override;
    procedure MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
    procedure KeyUp(Key: Word); override;
    procedure FocusChanged(Focused: Boolean); override;
  public
    constructor Create(AOwner: TComponent); override;
    procedure Click; override;
  published
    property Default: Boolean read FDefault write FDefault;
    property Cancel: Boolean read FCancel write FCancel;
    property ModalResult: TModalResult read FModalResult write FModalResult;
  end;

  TLabel = class(TGraphicControl)
  private
    FAlignment: TAlignment;
    FLayout: TTextLayout;
    FAutoSize: Boolean;
    FTransparent: Boolean;
    FWordWrap: Boolean;
    procedure SetAlignment(Value: TAlignment);
    procedure SetWordWrap(Value: Boolean);
  protected
    procedure Paint; override;
  public
    constructor Create(AOwner: TComponent); override;
  published
    property Alignment: TAlignment read FAlignment write SetAlignment;
    property Layout: TTextLayout read FLayout write FLayout;
    property AutoSize: Boolean read FAutoSize write FAutoSize;
    property Transparent: Boolean read FTransparent write FTransparent;
    property WordWrap: Boolean read FWordWrap write SetWordWrap;
  end;

  TImage = class(TGraphicControl)
  private
    FPicture: TPicture;
    FAutoSize: Boolean;
    FCenter: Boolean;
    FStretch: Boolean;
    procedure PictureChanged(Sender: TObject);
    procedure SetPicture(Value: TPicture);
    procedure SetAutoSize(Value: Boolean);
    function GetImageCanvas: TCanvas;
    function GetTransparent: Boolean;
    procedure SetTransparent(Value: Boolean);
  protected
    procedure Paint; override;
  public
    constructor Create(AOwner: TComponent); override;
    property Canvas: TCanvas read GetImageCanvas;
  published
    property Picture: TPicture read FPicture write SetPicture;
    property AutoSize: Boolean read FAutoSize write SetAutoSize;
    property Center: Boolean read FCenter write FCenter;
    property Stretch: Boolean read FStretch write FStretch;
    property Transparent: Boolean read GetTransparent write SetTransparent;
  end;

  { The page lays a real text field over it, which also brings up the keyboard of a phone. }
  TEdit = class(TWinControl)
  private
    FMaxLength: Integer;
    FOnChange: TNotifyEvent;
  protected
    procedure SetText(Value: string); override;
    procedure PaintSelf(Context: HDC); override;
    procedure FocusChanged(Focused: Boolean); override;
  public
    Selected: Boolean;
    constructor Create(AOwner: TComponent); override;
    procedure SelectAll;
    procedure Typed(Value: string);
  published
    property MaxLength: Integer read FMaxLength write FMaxLength;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  TTimer = class(TComponent)
  private
    FEnabled: Boolean;
    FInterval: Integer;
    FOnTimer: TNotifyEvent;
    FId: NativeInt;
    procedure Restart;
    procedure SetEnabled(Value: Boolean);
    procedure SetInterval(Value: Integer);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  published
    property Enabled: Boolean read FEnabled write SetEnabled;
    property Interval: Integer read FInterval write SetInterval;
    property OnTimer: TNotifyEvent read FOnTimer write FOnTimer;
  end;

  TMediaPlayer = class(TWinControl)
  private
    FFilm: THostFilm;
    FDisplay: TWinControl;
    FMode: TMPMode;
    FOnNotify: TNotifyEvent;
    procedure Ended;
  protected
    procedure PaintTo(Context: HDC); override;
  public
    FileName: string;
    DisplayRect: TRect;
    Notify: Boolean;
    destructor Destroy; override;
    procedure Open;
    procedure Play;
    procedure Stop;
    procedure Close;
    procedure Rewind;
    property Mode: TMPMode read FMode;
  published
    property Display: TWinControl read FDisplay write FDisplay;
    property OnNotify: TNotifyEvent read FOnNotify write FOnNotify;
  end;

  { Waves: one from a file or form, one that plays from memory. }
  TDaviWave = class(TComponent)
  private
    FFilename: string;
  public
    Bytes: TJSUint8Array;
    procedure LoadFromFile(AFileName: string);
  published
    property Filename: string read FFilename write FFilename;
  end;
  TDaviWavPlayer = class(TDaviWave)
  public
    procedure Play;
  end;

  IDirectSoundBuffer = class
  private
    FSound: THostSound;
  public
    destructor Destroy; override;
    procedure Play(Reserved, Priority, Flags: Integer);
    procedure Stop;
    procedure SetVolume(Value: Integer);
    procedure GetStatus(out Status: LongWord);
  end;

  TDaviEmbeddedFont = class(TComponent)
  private
    FFont: TFont;
    FFaceName: string;
    procedure SetFaceName(Value: string);
  public
    constructor Create(AOwner: TComponent); override;
    property Font: TFont read FFont;
  published
    property FaceName: string read FFaceName write SetFaceName;
  end;

  TForm = class(TWinControl)
  private
    FActiveControl: TWinControl;
    FActivated: Boolean;
    FKeyPreview: Boolean;
    FPosition: TPosition;
    FModalResult: TModalResult;
    FModalDone: TJSPromiseResolver;
    FOnActivate, FOnCreate, FOnDestroy, FOnShow, FOnHide: TNotifyEvent;
    FOnClose: TCloseEvent;
    FOnKeyDown: TKeyEvent;
    procedure SetActiveControl(Value: TWinControl);
    function GetActiveControl: TWinControl;
    procedure SetModalResult(Value: TModalResult);
  protected
    procedure Loaded; override;
    procedure VisibleChanging; override;
    procedure PaintSelf(Context: HDC); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure AfterConstruction; override;
    function ShowModal: TModalResult; async;
    procedure Close;
    procedure Release;
    property ActiveControl: TWinControl read GetActiveControl write SetActiveControl;
    property ModalResult: TModalResult read FModalResult write SetModalResult;
  published
    property KeyPreview: Boolean read FKeyPreview write FKeyPreview;
    property Position: TPosition read FPosition write FPosition;
    property OnActivate: TNotifyEvent read FOnActivate write FOnActivate;
    property OnCreate: TNotifyEvent read FOnCreate write FOnCreate;
    property OnDestroy: TNotifyEvent read FOnDestroy write FOnDestroy;
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnHide: TNotifyEvent read FOnHide write FOnHide;
    property OnClose: TCloseEvent read FOnClose write FOnClose;
    property OnKeyDown: TKeyEvent read FOnKeyDown write FOnKeyDown;
  end;

  TDataModule = class(TComponent)
  private
    FOnCreate: TNotifyEvent;
    FOnDestroy: TNotifyEvent;
  public
    constructor Create(AOwner: TComponent); override;
    procedure Finish;
  published
    property OnCreate: TNotifyEvent read FOnCreate write FOnCreate;
    property OnDestroy: TNotifyEvent read FOnDestroy write FOnDestroy;
  end;

  TApplication = class(TComponent)
  private
    FOver: Boolean;
  public
    MainForm: TForm;
    Title: string;
    HelpFile: string;
    ExeName: string;
    procedure HelpContext(Topic: Integer);
    procedure Terminate;
  end;

  TScreen = class
  public
    Width: Integer;
    Height: Integer;
  end;

  { An ini file as Windows keeps it: the first section and key of a name count, upper and lower case are the same. }
  TIniFile = class
  private
    FFileName: string;
    FLines: TStringList;
    FChanged: Boolean;
    function FindSection(const Section: string): Integer;
    function FindKey(const Section, Ident: string): Integer;
  public
    constructor Create(AFileName: string);
    destructor Destroy; override;
    function ReadString(const Section, Ident, Default: string): string; virtual;
    function ReadInteger(const Section, Ident: string; Default: Longint): Longint; virtual;
    function ReadBool(const Section, Ident: string; Default: Boolean): Boolean;
    procedure WriteString(const Section, Ident, Value: string);
    procedure WriteInteger(const Section, Ident: string; Value: Longint);
    procedure WriteBool(const Section, Ident: string; Value: Boolean);
    function SectionExists(const Section: string): Boolean;
    function ValueExists(const Section, Ident: string): Boolean;
    property FileName: string read FFileName;
  end;

  { A whole file in memory, with the types that a saved game has. }
  TFileStream = class
  private
    FName: string;
    FBytes: TJSUint8Array;
    FPosition: Integer;
    FWriting: Boolean;
    function Next(Count: Integer): Integer;
  public
    constructor Create(AFileName: string; Mode: Integer);
    destructor Destroy; override;
    function GetInteger: Integer;
    procedure PutInteger(Value: Integer);
    function GetName: string;
    procedure PutName(const Value: string);
    function GetBoolean: Boolean;
    procedure PutBoolean(Value: Boolean);
  end;

  TSearchRec = record
    Name: string;
    Found: TStringDynArray;
    Index: Integer;
  end;

  { What the page calls. }
  TMenuForPage = class
  public
    procedure Paint(Context: HDC; Scale: Double);
    procedure Mouse(Kind: string; X, Y: Integer);
    procedure Key(Code: Integer; Down: Boolean);
    function Targets: TJSArray;
    procedure Typed(Control: TEdit; Value: string);
    procedure Save;
  end;

var
  Host: THost; external name '$host';
  Application: TApplication;
  Screen: TScreen;
  ForPage: TMenuForPage;
  OnFinish: TNotifyEvent;
  OnSave: TNotifyEvent;

function FileExists(const Name: string): Boolean;
function DeleteFile(const Name: string): Boolean;
procedure RenameFile(const Name, NewName: string);
procedure CopyFile(const Name, NewName: string; FailIfExists: Boolean);
function FindFirst(const Mask: string; Attributes: Integer; out Rec: TSearchRec): Integer;
function FindNext(var Rec: TSearchRec): Integer;
procedure FindClose(var Rec: TSearchRec);
function ParamCount: Integer;
function ParamStr(Index: Integer): string;
function RGB(R, G, B: Integer): TColor;
function MulDiv(A, B, C: Integer): Integer;
procedure OffsetRect(var R: TRect; X, Y: Integer);
procedure FreeObject(Obj: TObject);
procedure Randomize;
procedure Beep;
procedure ShowMessage(const Text: string);
procedure DrawText(Context: HDC; const S: string; Count: Integer; var R: TRect; Flags: Integer);
procedure DrawTransparentDIB(Canvas: TCanvas; DIB: TGraphic; TransparentColor: TColor; const R: TRect);
procedure SetTimer(Control: TWinControl; Id, Interval: Integer; Reserved: TObject);
procedure KillTimer(Control: TWinControl; Id: Integer);
procedure GetCursorPos(out P: TPoint);
procedure PostMessage(Control: TWinControl; Msg, W, L: Integer);
function CreateWaveBuffer(Wave: TDaviWave): IDirectSoundBuffer;
function ColorCSS(Color: TColor): string;

implementation

type
  TTimerOfWindow = class
    Control: TWinControl;
    Id: Integer;
    Interval: NativeInt;
  end;

var
  Films: TList; // media players with an open film
  FocusedControl: TWinControl;
  Modals: TList; // the last one has the mouse and the keys
  UnderMouse: TControl;
  Captured: TControl;
  MousePlace: TPoint;
  Timers: TList;

{ Helpers }

function ColorCSS(Color: TColor): string;
begin
  case Color of
    clWindowText: Color := clBlack;
    clBtnFace: Color := clSilver;
    clWindow: Color := clWhite;
  end;
  Result := 'rgb(' + IntToStr(Color and 255) + ',' + IntToStr((Color shr 8) and 255) + ','
    + IntToStr((Color shr 16) and 255) + ')';
end;

function NewPixels(W, H: Integer): TJSHTMLCanvasElement;
begin
  Result := TJSHTMLCanvasElement(document.createElement('canvas'));
  Result.width := W;
  Result.height := H;
end;

function PlainName(const Name: string): string;
var
  I: Integer;
begin
  I := Length(Name);
  while (I > 0) and not (Name[I] in ['\', '/', ':']) do
    Dec(I);
  Result := LowerCase(Copy(Name, I + 1, Length(Name)));
end;

function FileExists(const Name: string): Boolean;
begin
  Result := (Name <> '') and Host.has(PlainName(Name));
end;

function DeleteFile(const Name: string): Boolean;
begin
  Result := FileExists(Name);
  if Result then
    Host.remove(PlainName(Name));
end;

procedure RenameFile(const Name, NewName: string);
begin
  CopyFile(Name, NewName, False);
  DeleteFile(Name);
end;

procedure CopyFile(const Name, NewName: string; FailIfExists: Boolean);
begin
  if FileExists(Name) and not (FailIfExists and FileExists(NewName)) then
    Host.write(PlainName(NewName), Host.read(PlainName(Name)));
end;

function FindFirst(const Mask: string; Attributes: Integer; out Rec: TSearchRec): Integer;
var
  Start, Finish, Name: string;
begin
  Name := PlainName(Mask);
  Start := Copy(Name, 1, Pos('*', Name) - 1);
  Finish := Copy(Name, Pos('*', Name) + 1, Length(Name));
  Rec.Index := -1;
  Rec.Found := nil;
  for Name in Host.list do
    if (Copy(Name, 1, Length(Start)) = Start) and
      (Copy(Name, Length(Name) - Length(Finish) + 1, Length(Finish)) = Finish) then
      Rec.Found := Concat(Rec.Found, [Name]);
  Result := FindNext(Rec);
end;

function FindNext(var Rec: TSearchRec): Integer;
begin
  Inc(Rec.Index);
  Result := 18;
  if Rec.Index < Length(Rec.Found) then
  begin
    Rec.Name := Rec.Found[Rec.Index];
    Result := 0;
  end;
end;

procedure FindClose(var Rec: TSearchRec);
begin
  Rec.Found := nil;
end;

function ParamCount: Integer;
begin
  Result := 1;
end;

function ParamStr(Index: Integer): string;
begin
  if Host.firstTime then
    Result := '/FirstTime'
  else
    Result := '/Default';
end;

function RGB(R, G, B: Integer): TColor;
begin
  Result := R or G shl 8 or B shl 16;
end;

function MulDiv(A, B, C: Integer): Integer;
begin
  Result := Trunc(A * B / C + 0.5);
end;

procedure OffsetRect(var R: TRect; X, Y: Integer);
begin
  R := Rect(R.Left + X, R.Top + Y, R.Right + X, R.Bottom + Y);
end;

procedure FreeObject(Obj: TObject);
begin
  if Obj <> nil then
    Obj.Destroy;
end;

{ The browser's numbers are random from the start. }
procedure Randomize;
begin
end;

procedure Beep;
begin
end;

procedure ShowMessage(const Text: string);
begin
  Host.message(Text);
end;

{ The files have the letters of Windows, code page 1252. }
function TextOf(Bytes: TJSUint8Array): string; assembler;
asm
  return new TextDecoder("windows-1252").decode(Bytes);
end;

function BytesOf(const S: string): TJSUint8Array; assembler;
asm
  var table = $impl.Letters;
  if (!table) {
    table = $impl.Letters = new Map();
    var all = new TextDecoder("windows-1252").decode(Uint8Array.from({ length: 256 }, function (_, i) { return i; }));
    for (var i = 0; i < 256; i++) table.set(all[i], i);
  }
  return Uint8Array.from(S, function (letter) { return table.has(letter) ? table.get(letter) : 63; });
end;

{ The form that has the mouse and the keys: the last modal one, or the main form. }
function TopForm: TForm;
begin
  if Modals.Count > 0 then
    Result := TForm(Modals[Modals.Count - 1])
  else
    Result := Application.MainForm;
end;

function Inside(Control: TControl; Form: TControl): Boolean;
begin
  while (Control <> nil) and (Control <> Form) do
    Control := Control.Parent;
  Result := Control <> nil;
end;

function CompareTabOrder(A, B: JSValue): Integer;
begin
  Result := TWinControl(A).FTabOrder - TWinControl(B).FTabOrder;
end;

{ The controls that Tab goes through. }
function TabOrderOf(Parent: TWinControl): TFPList;
var
  Here: TList;
  I, J: Integer;
  Control: TWinControl;
  Below: TFPList;
begin
  Result := TFPList.Create;
  if Parent = nil then
    Exit;
  Here := TList.Create;
  for I := 0 to Parent.ControlCount - 1 do
    if Parent.Controls[I] is TWinControl then
      Here.Add(Parent.Controls[I]);
  Here.Sort(@CompareTabOrder);
  for I := 0 to Here.Count - 1 do
  begin
    Control := TWinControl(Here[I]);
    if not (Control.FVisible and Control.FEnabled) then
      Continue;
    if Control.FTabStop then
      Result.Add(Control);
    Below := TabOrderOf(Control);
    for J := 0 to Below.Count - 1 do
      Result.Add(Below[J]);
  end;
end;

{ Runs a handler that may be a promise, so that an error in it reaches the page. }
procedure Report(Value: JSValue); assembler;
asm
  if (Value && typeof Value.catch === "function") Value.catch(function (e) { $host.error(e); });
end;

procedure Fire(Event: TNotifyEvent; Sender: TObject); assembler;
asm
  if (Event) $impl.Report(Event(Sender));
end;

{ Text. The height of a Delphi font is that of the letters, or of the line when it is positive. }

function LineHeight(Context: HDC): Double; assembler;
asm
  var gdi = $host.metrics(Context.font);
  if (gdi) return gdi.ascent + gdi.descent;
  var m = Context.measureText("Hg");
  return Math.round(m.fontBoundingBoxAscent) + Math.round(m.fontBoundingBoxDescent);
end;

function Ascent(Context: HDC): Double; assembler;
asm
  var gdi = $host.metrics(Context.font);
  if (gdi) return gdi.ascent;
  return Math.round(Context.measureText("Hg").fontBoundingBoxAscent);
end;

function TextWide(Context: HDC; const S: string): Double; assembler;
asm
  var gdi = $host.metrics(Context.font);
  return gdi ? gdi.width(S) : Context.measureText(S).width;
end;

{ A line as wide as Windows makes it: without kerning, the rest divided over the letters. }
procedure DrawLine(Context: HDC; const S: string; X, Y: Double); assembler;
asm
  if (S && $host.metrics(Context.font)) {
    Context.fontKerning = "none";
    Context.letterSpacing = "0px";
    Context.letterSpacing = (($impl.TextWide(Context, S) - Context.measureText(S).width) / S.length) + "px";
  }
  Context.fillText(S, X, Y);
  Context.letterSpacing = "0px";
end;

function BreakLines(Context: HDC; const S: string; Width: Integer; Wrap: Boolean): TStringDynArray;
var
  Paragraph, Line, Word: string;
begin
  Result := nil;
  for Paragraph in S.Replace(#13#10, #10).Replace(#13, #10).Split([#10]) do
  begin
    if not Wrap then
    begin
      Result := Concat(Result, [Paragraph]);
      Continue;
    end;
    Line := '';
    for Word in Paragraph.Split([' ']) do
      if Line = '' then
        Line := Word
      else if TextWide(Context, Line + ' ' + Word) > Width then
      begin
        Result := Concat(Result, [Line]);
        Line := Word;
      end
      else
        Line := Line + ' ' + Word;
    Result := Concat(Result, [Line]);
  end;
end;

{ A single & marks the letter of a shortcut, two are an & }
function WithoutMarks(const S: string): string; assembler;
asm
  return S.replace(/&(&?)/g, "$1");
end;

procedure DrawText(Context: HDC; const S: string; Count: Integer; var R: TRect; Flags: Integer);
var
  Lines: TStringDynArray;
  Line: string;
  X, Y, High: Double;
begin
  if Flags and DT_SINGLELINE <> 0 then
    Lines := [WithoutMarks(S)]
  else
    Lines := BreakLines(Context, WithoutMarks(S), R.Right - R.Left, Flags and DT_WORDBREAK <> 0);
  High := LineHeight(Context);
  Y := R.Top;
  // Windows looks at the vertical place for single lines only
  if Flags and DT_SINGLELINE <> 0 then
    if Flags and DT_VCENTER <> 0 then
      Y := R.Top + Trunc((R.Bottom - R.Top - High) / 2)
    else if Flags and DT_BOTTOM <> 0 then
      Y := R.Bottom - High;
  Context.save;
  Context.beginPath;
  Context.rect(R.Left, R.Top, R.Right - R.Left, R.Bottom - R.Top);
  Context.clip;
  Context.textBaseline := 'alphabetic';
  for Line in Lines do
  begin
    X := R.Left;
    if Flags and DT_CENTER <> 0 then
      X := R.Left + Trunc((R.Right - R.Left - TextWide(Context, Line)) / 2)
    else if Flags and DT_RIGHT <> 0 then
      X := R.Right - TextWide(Context, Line);
    DrawLine(Context, Line, X, Y + Ascent(Context));
    Y := Y + High;
  end;
  Context.restore;
end;

{ TFont }

constructor TFont.Create;
begin
  inherited Create;
  FName := 'MS Sans Serif';
  FHeight := -11;
  FColor := clWindowText;
end;

procedure TFont.Assign(Source: TPersistent);
var
  From: TFont;
begin
  From := Source as TFont;
  FName := From.FName;
  FHeight := From.FHeight;
  FColor := From.FColor;
  FStyle := From.FStyle;
  Changed;
end;

procedure TFont.Changed;
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TFont.SetName(Value: string);
begin
  FName := Value;
  Changed;
end;

procedure TFont.SetHeight(Value: Integer);
begin
  FHeight := Value;
  Changed;
end;

procedure TFont.SetColor(Value: TColor);
begin
  FColor := Value;
  Changed;
end;

procedure TFont.SetStyle(Value: TFontStyles);
begin
  FStyle := Value;
  Changed;
end;

function TFont.GetSize: Integer;
begin
  Result := -MulDiv(FHeight, 72, 96);
end;

procedure TFont.SetSize(Value: Integer);
begin
  Height := -MulDiv(Value, 96, 72);
end;

function TFont.CSS: string;
begin
  Result := IntToStr(Abs(FHeight)) + 'px "menu ' + FName + '", "Liberation Sans", Arial, sans-serif';
  if fsBold in FStyle then
    Result := 'bold ' + Result;
  if fsItalic in FStyle then
    Result := 'italic ' + Result;
end;

{ TCanvas }

constructor TCanvas.Create;
begin
  FFont := TFont.Create;
  FBrush := TBrush.Create;
  FBrush.Color := clWhite;
  FPen := TPen.Create;
end;

procedure TCanvas.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

function TCanvas.GetHandle: HDC;
begin
  Result := FContext;
  if Result <> nil then
  begin
    Result.font := FFont.CSS;
    Result.fillStyle := ColorCSS(FFont.Color);
  end;
end;

procedure TCanvas.Drawn;
begin
  if Assigned(FOnDraw) then
    FOnDraw(Self);
end;

procedure TCanvas.Draw(X, Y: Integer; Graphic: TGraphic);
begin
  if (Graphic <> nil) and not Graphic.Empty then
    FContext.drawImage(Graphic.Source, X, Y);
  Drawn;
end;

procedure TCanvas.StretchDraw(const R: TRect; Graphic: TGraphic);
begin
  if (Graphic <> nil) and not Graphic.Empty then
    FContext.drawImage(Graphic.Source, R.Left, R.Top, R.Right - R.Left, R.Bottom - R.Top);
  Drawn;
end;

procedure TCanvas.CopyRect(const Dest: TRect; Source: TCanvas; const From: TRect);
begin
  FContext.drawImage(TJSHTMLCanvasElement(Source.FContext.canvas), From.Left, From.Top, From.Right - From.Left,
    From.Bottom - From.Top, Dest.Left, Dest.Top, Dest.Right - Dest.Left, Dest.Bottom - Dest.Top);
  Drawn;
end;

procedure TCanvas.FillRect(const R: TRect);
begin
  FContext.fillStyle := ColorCSS(FBrush.Color);
  FContext.fillRect(R.Left, R.Top, R.Right - R.Left, R.Bottom - R.Top);
  Drawn;
end;

procedure TCanvas.FrameRect(const R: TRect);
begin
  FContext.strokeStyle := ColorCSS(FBrush.Color);
  FContext.lineWidth := 1;
  FContext.strokeRect(R.Left + 0.5, R.Top + 0.5, R.Right - R.Left - 1, R.Bottom - R.Top - 1);
  Drawn;
end;

procedure TCanvas.MoveTo(X, Y: Integer);
begin
  FX := X;
  FY := Y;
end;

procedure TCanvas.LineTo(X, Y: Integer);
begin
  FContext.strokeStyle := ColorCSS(FPen.Color);
  FContext.lineWidth := 1;
  FContext.beginPath;
  FContext.moveTo(FX + 0.5, FY + 0.5);
  FContext.lineTo(X + 0.5, Y + 0.5);
  FContext.stroke;
  MoveTo(X, Y);
  Drawn;
end;

{ TGraphic }

constructor TGraphic.Create;
begin
  inherited Create;
  FTransparentColor := clDefault;
  BitCount := 24;
end;

procedure TGraphic.Changed;
begin
  FKeyed := nil;
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TGraphic.CanvasDrawn(Sender: TObject);
begin
  Changed;
end;

procedure TGraphic.Resize(AWidth, AHeight: Integer);
var
  Old: TJSHTMLCanvasElement;
begin
  FWidth := AWidth;
  FHeight := AHeight;
  Old := FPixels;
  FPixels := nil;
  FCanvas := nil;
  if (AWidth > 0) and (AHeight > 0) then
  begin
    FPixels := NewPixels(AWidth, AHeight);
    if Old <> nil then
      Canvas.FContext.drawImage(Old, 0, 0);
  end;
  Changed;
end;

procedure TGraphic.SetWidth(Value: Integer);
begin
  Resize(Value, FHeight);
end;

procedure TGraphic.SetHeight(Value: Integer);
begin
  Resize(FWidth, Value);
end;

procedure TGraphic.SetTransparent(Value: Boolean);
begin
  if FTransparent <> Value then
  begin
    FTransparent := Value;
    FKeyed := nil;
  end;
end;

procedure TGraphic.SetTransparentColor(Value: TColor);
begin
  FTransparentColor := Value;
  FTransparent := True;
  FKeyed := nil;
end;

function TGraphic.GetCanvas: TCanvas;
begin
  if FCanvas = nil then
  begin
    FCanvas := TCanvas.Create;
    FCanvas.FContext := TJSCanvasRenderingContext2D(FPixels.getContext('2d', TJSObject.New));
    FCanvas.FOnDraw := CanvasDrawn;
  end;
  Result := FCanvas;
end;

{ The screen had 16-bit colours, so colours that are the same there are the same here. }
procedure MakeTransparent(Source, Target: TJSHTMLCanvasElement; Color: Integer); assembler;
asm
  var context = Source.getContext("2d");
  var picture = context.getImageData(0, 0, Source.width, Source.height), d = picture.data;
  var at = Color === 0x20000000 ? (Source.height - 1) * Source.width * 4 : -1;
  var r = at < 0 ? Color & 255 : d[at], g = at < 0 ? Color >> 8 & 255 : d[at + 1], b = at < 0 ? Color >> 16 & 255 : d[at + 2];
  for (var i = 0; i < d.length; i += 4)
    if (d[i] >> 3 === r >> 3 && d[i + 1] >> 2 === g >> 2 && d[i + 2] >> 3 === b >> 3) d[i + 3] = 0;
  Target.getContext("2d").putImageData(picture, 0, 0);
end;

function TGraphic.Source: TJSHTMLCanvasElement;
begin
  if not FTransparent then
    Exit(FPixels);
  if FKeyed = nil then
  begin
    FKeyed := NewPixels(FWidth, FHeight);
    MakeTransparent(FPixels, FKeyed, FTransparentColor);
  end;
  Result := FKeyed;
end;

{ Windows bitmaps of 1, 4, 8 and 24 bits without compression, which is all there is. }
function ReadBitmap(Bytes: TJSUint8Array): TJSHTMLCanvasElement; assembler;
asm
  var v = new DataView(Bytes.buffer, Bytes.byteOffset, Bytes.byteLength);
  if (Bytes[0] !== 66 || Bytes[1] !== 77 || v.getUint32(30, true) !== 0) throw new Error("not a plain bitmap");
  var start = v.getUint32(10, true), colours = 14 + v.getUint32(14, true);
  var w = v.getInt32(18, true), high = v.getInt32(22, true), h = Math.abs(high), bits = v.getUint16(28, true);
  var row = (w * bits + 31 >> 5) * 4, picture = new ImageData(w, h), d = picture.data, o = 0;
  for (var y = 0; y < h; y++) {
    var p = start + (high > 0 ? h - 1 - y : y) * row;
    for (var x = 0; x < w; x++, o += 4) {
      var c = bits >= 24 ? p + x * (bits >> 3)
        : colours + 4 * (Bytes[p + (x * bits >> 3)] >> 8 - bits - (x * bits & 7) & (1 << bits) - 1);
      d[o] = Bytes[c + 2]; d[o + 1] = Bytes[c + 1]; d[o + 2] = Bytes[c]; d[o + 3] = 255;
    }
  }
  var canvas = $impl.NewPixels(w, h);
  canvas.getContext("2d").putImageData(picture, 0, 0);
  return canvas;
end;

procedure TGraphic.LoadFromBytes(Bytes: TJSUint8Array);
begin
  FPixels := ReadBitmap(Bytes);
  FCanvas := nil;
  FWidth := FPixels.width;
  FHeight := FPixels.height;
  Changed;
end;

procedure TGraphic.LoadFromFile(FileName: string);
begin
  LoadFromBytes(Host.read(PlainName(FileName)));
end;

procedure TGraphic.Assign(Source: TPersistent);
var
  From: TGraphic;
begin
  From := Source as TGraphic;
  FPixels := nil;
  FTransparent := From.FTransparent;
  FTransparentColor := From.FTransparentColor;
  Resize(From.FWidth, From.FHeight);
  if FPixels <> nil then
    Canvas.FContext.drawImage(From.FPixels, 0, 0);
  Changed;
end;

procedure TGraphic.Clear;
begin
  FPixels := nil;
  Resize(0, 0);
end;

function TGraphic.Empty: Boolean;
begin
  Result := FPixels = nil;
end;

{ For a picture that gives a shape: black is outside. }
function TGraphic.Opaque(X, Y: Integer): Boolean; assembler;
asm
  var d = this.FPixels.getContext("2d").getImageData(X, Y, 1, 1).data;
  return d[0] + d[1] + d[2] > 0;
end;

procedure DrawTransparentDIB(Canvas: TCanvas; DIB: TGraphic; TransparentColor: TColor; const R: TRect);
var
  Was: Boolean;
  Color: TColor;
begin
  if DIB.Empty then
    Exit;
  Was := DIB.FTransparent;
  Color := DIB.FTransparentColor;
  if Was and (TransparentColor = clDefault) then
    TransparentColor := clWhite;
  if not Was or (Color <> TransparentColor) then
    DIB.TransparentColor := TransparentColor;
  Canvas.StretchDraw(R, DIB);
end;

{ TDaviLinkedDIB }

constructor TDaviLinkedDIB.Create(AOwner: TComponent);
begin
  inherited Create;
  FStorage := SL_EXTERNAL;
  FDIB := TDIB.Create;
end;

procedure TDaviLinkedDIB.Assign(Source: TPersistent);
begin
  FDIB.Assign((Source as TDaviLinkedDIB).FDIB);
end;

procedure TDaviLinkedDIB.SetFilename(Value: string);
begin
  FFilename := Value;
  if Value <> '' then
    FDIB.LoadFromFile(Value);
end;

{ TPicture }

constructor TPicture.Create;
begin
  inherited Create;
  FBitmap := TBitmap.Create;
end;

procedure TPicture.Assign(Source: TPersistent);
begin
  FBitmap.Assign((Source as TPicture).FBitmap);
end;

procedure TPicture.SetBitmap(Value: TBitmap);
begin
  FBitmap.Assign(Value);
end;

procedure TPicture.LoadFromFile(FileName: string);
begin
  FBitmap.LoadFromFile(FileName);
end;

{ TControl }

constructor TControl.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FVisible := True;
  FEnabled := True;
  FColor := clBtnFace;
  FFont := TFont.Create;
  FFont.OnChange := FontChanged;
end;

destructor TControl.Destroy;
begin
  if UnderMouse = Self then
    UnderMouse := nil;
  if Captured = Self then
    Captured := nil;
  Parent := nil;
  inherited Destroy;
end;

procedure TControl.FontChanged(Sender: TObject);
begin
  Perform(CM_FONTCHANGED, 0, 0);
  Invalidate;
end;

procedure TControl.SetBounds(ALeft, ATop, AWidth, AHeight: Integer);
begin
  FLeft := ALeft;
  FTop := ATop;
  FWidth := AWidth;
  FHeight := AHeight;
  Invalidate;
end;

procedure TControl.SetLeft(Value: Integer);
begin
  SetBounds(Value, FTop, FWidth, FHeight);
end;

procedure TControl.SetTop(Value: Integer);
begin
  SetBounds(FLeft, Value, FWidth, FHeight);
end;

procedure TControl.SetWidth(Value: Integer);
begin
  SetBounds(FLeft, FTop, Value, FHeight);
end;

procedure TControl.SetHeight(Value: Integer);
begin
  SetBounds(FLeft, FTop, FWidth, Value);
end;

procedure TControl.SetVisible(Value: Boolean);
begin
  if FVisible <> Value then
  begin
    FVisible := Value;
    VisibleChanging;
    Invalidate;
  end;
end;

procedure TControl.VisibleChanging;
begin
end;

procedure TControl.SetEnabled(Value: Boolean);
begin
  if FEnabled <> Value then
  begin
    FEnabled := Value;
    Perform(CM_ENABLEDCHANGED, 0, 0);
    Invalidate;
  end;
end;

procedure TControl.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

procedure TControl.SetColor(Value: TColor);
begin
  FColor := Value;
  Invalidate;
end;

procedure TControl.SetText(Value: string);
begin
  FText := Value;
  Invalidate;
end;

procedure TControl.SetAlign(Value: TAlign);
begin
  FAlign := Value;
  if (Value = alClient) and (Parent <> nil) then
    SetBounds(0, 0, Parent.Width, Parent.Height);
end;

procedure TControl.SetParent(Value: TWinControl);
begin
  if FParent = Value then
    Exit;
  Invalidate;
  if FParent <> nil then
    FParent.FControls.Remove(Self);
  FParent := Value;
  if FParent <> nil then
    FParent.FControls.Add(Self);
  Invalidate;
end;

function TControl.GetClientRect: TRect;
begin
  Result := Rect(0, 0, FWidth, FHeight);
end;

function TControl.BoundsRect: TRect;
begin
  Result := Rect(FLeft, FTop, FLeft + FWidth, FTop + FHeight);
end;

function TControl.Origin: TPoint;
var
  Control: TControl;
begin
  Result := Point(0, 0);
  Control := Self;
  while Control <> nil do
  begin
    Result := Point(Result.X + Control.FLeft, Result.Y + Control.FTop);
    Control := Control.Parent;
  end;
end;

function TControl.ScreenToClient(const P: TPoint): TPoint;
begin
  Result := Point(P.X - Origin.X, P.Y - Origin.Y);
end;

function TControl.Showing: Boolean;
begin
  Result := FVisible and ((FParent = nil) or FParent.Showing);
end;

procedure TControl.Perform(Msg: Integer; WParam, LParam: NativeInt);
var
  Message: TMessage;
begin
  Message.Msg := Msg;
  Message.WParam := WParam;
  Message.LParam := LParam;
  Message.TimerID := WParam;
  Dispatch(Message);
end;

procedure TControl.Invalidate;
begin
  Host.invalidate;
end;

procedure TControl.Click;
begin
  Fire(FOnClick, Self);
end;

procedure TControl.Show;
begin
  Visible := True;
end;

procedure TControl.Hide;
begin
  Visible := False;
end;

procedure TControl.BringToFront;
var
  Was: TWinControl;
begin
  Was := FParent;
  if Was <> nil then
  begin
    Was.FControls.Remove(Self);
    Was.FControls.Add(Self);
    Invalidate;
  end;
end;

procedure TControl.MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseDown) then
    FOnMouseDown(Self, Button, Shift, X, Y);
end;

procedure TControl.MouseMove(Shift: TShiftState; X, Y: Integer);
begin
end;

procedure TControl.MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
end;

function TControl.Hit(X, Y: Integer): Boolean;
begin
  Result := FVisible and FEnabled and (X >= 0) and (Y >= 0) and (X < FWidth) and (Y < FHeight);
end;

procedure TControl.PaintTo(Context: HDC);
begin
end;

{ TGraphicControl, TCustomControl }

constructor TGraphicControl.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
end;

procedure TGraphicControl.Paint;
begin
end;

procedure TGraphicControl.PaintTo(Context: HDC);
begin
  FCanvas.FContext := Context;
  Paint;
end;

constructor TCustomControl.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
end;

procedure TCustomControl.Paint;
begin
end;

procedure TCustomControl.PaintSelf(Context: HDC);
begin
  FCanvas.FContext := Context;
  Paint;
end;

{ TWinControl }

constructor TWinControl.Create(AOwner: TComponent);
begin
  FControls := TList.Create;
  inherited Create(AOwner);
end;

destructor TWinControl.Destroy;
var
  I: Integer;
begin
  for I := Timers.Count - 1 downto 0 do
    if TTimerOfWindow(Timers[I]).Control = Self then
      KillTimer(Self, TTimerOfWindow(Timers[I]).Id);
  if FocusedControl = Self then
  begin
    FocusedControl := nil;
    Host.edit(nil);
  end;
  while FControls.Count > 0 do
    TControl(FControls[FControls.Count - 1]).Parent := nil;
  inherited Destroy;
end;

function TWinControl.GetControl(Index: Integer): TControl;
begin
  Result := TControl(FControls[Index]);
end;

function TWinControl.GetHandle: TWinControl;
begin
  Result := Self;
end;

function TWinControl.ControlCount: Integer;
begin
  Result := FControls.Count;
end;

procedure TWinControl.PaintSelf(Context: HDC);
begin
end;

procedure TWinControl.PaintTo(Context: HDC);
var
  I: Integer;
  Player: TMediaPlayer;

  procedure PaintChildren(Windows: Boolean);
  var
    I: Integer;
    Child: TControl;
  begin
    for I := 0 to FControls.Count - 1 do
    begin
      Child := TControl(FControls[I]);
      if Child.FVisible and ((Child is TWinControl) = Windows) then
      begin
        Context.save;
        Context.translate(Child.FLeft, Child.FTop);
        Context.beginPath;
        Context.rect(0, 0, Child.FWidth, Child.FHeight);
        Context.clip;
        Child.PaintTo(Context);
        Context.restore;
      end;
    end;
  end;

begin
  PaintSelf(Context);
  for I := 0 to Films.Count - 1 do
  begin
    Player := TMediaPlayer(Films[I]);
    if Player.Display = Self then
      Player.FFilm.draw(Context, Player.DisplayRect.Left, Player.DisplayRect.Top,
        Player.DisplayRect.Right - Player.DisplayRect.Left, Player.DisplayRect.Bottom - Player.DisplayRect.Top);
  end;
  PaintChildren(False);
  PaintChildren(True);
end;

procedure TWinControl.KeyDown(var Key: Word; Shift: TShiftState);
begin
end;

procedure TWinControl.KeyUp(Key: Word);
begin
end;

function TWinControl.WantsArrows: Boolean;
var
  Message: TMessage;
begin
  Message.Msg := WM_GETDLGCODE;
  Message.Result := 0;
  Dispatch(Message);
  Result := Message.Result and DLGC_WANTARROWS <> 0;
end;

function TWinControl.WantsAllKeys: Boolean;
var
  Message: TMessage;
begin
  Message.Msg := WM_GETDLGCODE;
  Message.Result := 0;
  Dispatch(Message);
  Result := Message.Result and DLGC_WANTALLKEYS <> 0;
end;

procedure TWinControl.FocusChanged(Focused: Boolean);
begin
  if Focused then
    Fire(FOnEnter, Self)
  else
    Fire(FOnExit, Self);
end;

function TWinControl.Focused: Boolean;
begin
  Result := FocusedControl = Self;
end;

procedure LoseFocus;
var
  Was: TWinControl;
begin
  Was := FocusedControl;
  FocusedControl := nil;
  if Was <> nil then
    Was.FocusChanged(False);
end;

procedure TWinControl.SetFocus;
var
  Was: TWinControl;
  Form: TControl;
begin
  Was := FocusedControl;
  if Was = Self then
    Exit;
  { A form under a modal one is disabled: it only remembers. }
  if (Modals.Count > 0) and not Inside(Self, TopForm) then
  begin
    Form := Self;
    while Form.Parent <> nil do
      Form := Form.Parent;
    if Form is TForm then
      TForm(Form).FActiveControl := Self;
    Exit;
  end;
  FocusedControl := Self;
  { Windows leaves a button as it is when another form opens over it. }
  if (Was <> nil) and not ((Modals.Count > 0) and (Was is TButton) and not Inside(Was, TopForm)) then
    Was.FocusChanged(False);
  if FocusedControl = Self then
    FocusChanged(True);
  Invalidate;
end;

procedure TPanel.PaintSelf(Context: HDC);
begin
  Context.fillStyle := ColorCSS(Color);
  Context.fillRect(0, 0, Width, Height);
end;

{ TButton }

function TButtonControl.GetChecked: Boolean;
begin
  Result := False;
end;

procedure TButtonControl.SetChecked(Value: Boolean);
begin
end;

constructor TButton.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  TabStop := True;
  SetBounds(0, 0, 75, 25);
end;

procedure TButton.SetButtonStyle(ADefault: Boolean);
begin
end;

procedure TButton.FocusChanged(Focused: Boolean);
begin
  SetButtonStyle(Focused);
  FPressed := False;
  inherited FocusChanged(Focused);
end;

procedure TButton.PaintSelf(Context: HDC);
var
  Message: TMessage;
begin
  Message.Msg := CN_DRAWITEM;
  Message.DC := Context;
  if FPressed then
    Message.ItemState := ODS_SELECTED;
  if Focused then
    Message.ItemState := Message.ItemState or ODS_FOCUS;
  Dispatch(Message);
end;

procedure TButton.MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  SetFocus;
  FPressed := True;
  Invalidate;
  inherited MouseDown(Button, Shift, X, Y);
end;

procedure TButton.MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
var
  Was: Boolean;
begin
  Was := FPressed;
  FPressed := False;
  Invalidate;
  inherited MouseUp(Button, Shift, X, Y);
  if Was and Hit(X, Y) then
    Click;
end;

procedure TButton.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if Key = VK_SPACE then
    FPressed := True;
end;

procedure TButton.KeyUp(Key: Word);
var
  Was: Boolean;
begin
  Was := FPressed;
  FPressed := False;
  if Was and (Key = VK_SPACE) then
    Click;
end;

procedure TButton.Click;
var
  Form: TControl;
begin
  Form := Self;
  while Form.Parent <> nil do
    Form := Form.Parent;
  if (FModalResult <> mrNone) and (Form is TForm) then
    TForm(Form).ModalResult := FModalResult;
  inherited Click;
end;

{ TLabel }

constructor TLabel.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FAutoSize := True;
end;

procedure TLabel.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  Invalidate;
end;

procedure TLabel.SetWordWrap(Value: Boolean);
begin
  FWordWrap := Value;
  Invalidate;
end;

procedure TLabel.Paint;
var
  R: TRect;
  Flags: Integer;
  Context: HDC;
  High, Wide: Integer;
  Lines: TStringDynArray;
begin
  Canvas.Font := Font;
  Context := Canvas.Handle;
  Lines := BreakLines(Context, WithoutMarks(Caption), Width, FWordWrap);
  High := Trunc(Length(Lines) * LineHeight(Context));
  if FAutoSize then
  begin
    Wide := Width;
    if not FWordWrap then
      Wide := Ceil(TextWide(Context, Lines[0]));
    if (Wide <> Width) or (High <> Height) then
    begin
      // like Delphi, a label that fits its text keeps the side it is aligned to
      if FAlignment = taRightJustify then
        Left := Left + Width - Wide
      else if FAlignment = taCenter then
        Left := Left + (Width - Wide) div 2;
      Width := Wide;
      Height := High;
      Exit;
    end;
  end;
  if not FTransparent then
  begin
    Canvas.Brush.Color := Color;
    Canvas.FillRect(ClientRect);
  end;
  R := ClientRect;
  if FLayout = tlCenter then
    R.Top := (Height - High) div 2
  else if FLayout = tlBottom then
    R.Top := Height - High;
  Flags := 0;
  if FAlignment = taCenter then
    Flags := DT_CENTER
  else if FAlignment = taRightJustify then
    Flags := DT_RIGHT;
  if FWordWrap then
    Flags := Flags or DT_WORDBREAK;
  DrawText(Canvas.Handle, Caption, -1, R, Flags);
end;

{ TImage }

constructor TImage.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FPicture := TPicture.Create;
  FPicture.Bitmap.OnChange := PictureChanged;
  SetBounds(0, 0, 105, 105);
end;

procedure TImage.PictureChanged(Sender: TObject);
begin
  SetAutoSize(FAutoSize);
  Invalidate;
end;

procedure TImage.SetAutoSize(Value: Boolean);
begin
  FAutoSize := Value;
  if FAutoSize and not FPicture.Bitmap.Empty then
    SetBounds(Left, Top, FPicture.Bitmap.Width, FPicture.Bitmap.Height);
end;

procedure TImage.SetPicture(Value: TPicture);
begin
  FPicture.Assign(Value);
end;

function TImage.GetImageCanvas: TCanvas;
begin
  if FPicture.Bitmap.Empty then
    FPicture.Bitmap.Resize(Width, Height);
  Result := FPicture.Bitmap.Canvas;
end;

function TImage.GetTransparent: Boolean;
begin
  Result := FPicture.Bitmap.Transparent;
end;

procedure TImage.SetTransparent(Value: Boolean);
begin
  FPicture.Bitmap.Transparent := Value;
  Invalidate;
end;

procedure TImage.Paint;
var
  Bitmap: TBitmap;
begin
  Bitmap := FPicture.Bitmap;
  if FStretch then
    FCanvas.StretchDraw(ClientRect, Bitmap)
  else if FCenter then
    FCanvas.Draw((Width - Bitmap.Width) div 2, (Height - Bitmap.Height) div 2, Bitmap)
  else
    FCanvas.Draw(0, 0, Bitmap);
end;

{ TEdit }

constructor TEdit.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  TabStop := True;
end;

procedure TEdit.SetText(Value: string);
begin
  if Text = Value then
    Exit;
  inherited SetText(Value);
  Fire(FOnChange, Self);
  if Focused then
    Host.edit(Self);
end;

{ The player typed: the field on the page already has it. }
procedure TEdit.Typed(Value: string);
begin
  Selected := False;
  inherited SetText(Value);
  Fire(FOnChange, Self);
end;

procedure TEdit.SelectAll;
begin
  Selected := True;
  if Focused then
    Host.edit(Self);
end;

procedure TEdit.FocusChanged(Focused: Boolean);
begin
  if Focused then
    Host.edit(Self)
  else
    Host.edit(nil);
  inherited FocusChanged(Focused);
end;

procedure TEdit.PaintSelf(Context: HDC);
var
  R: TRect;
begin
  Context.fillStyle := ColorCSS(Color);
  Context.fillRect(0, 0, Width, Height);
  if Focused then
    Exit;
  Context.font := Font.CSS;
  Context.fillStyle := ColorCSS(Font.Color);
  R := Rect(2, 0, Width, Height);
  DrawText(Context, StringReplace(Text, '&', '&&', [rfReplaceAll]), -1, R, DT_SINGLELINE or DT_VCENTER);
end;

{ TTimer }

constructor TTimer.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FEnabled := True;
  FInterval := 1000;
end;

destructor TTimer.Destroy;
begin
  Enabled := False;
  inherited Destroy;
end;

procedure TTimer.Restart;
begin
  if FId <> 0 then
    window.clearInterval(FId);
  FId := 0;
  if FEnabled and (FInterval > 0) and Assigned(FOnTimer) then
    FId := window.setInterval(
      procedure
      begin
        if not Application.FOver then
          Fire(FOnTimer, Self);
      end, FInterval);
end;

procedure TTimer.SetEnabled(Value: Boolean);
begin
  if FEnabled <> Value then
  begin
    FEnabled := Value;
    Restart;
  end;
end;

procedure TTimer.SetInterval(Value: Integer);
begin
  if FInterval <> Value then
  begin
    FInterval := Value;
    Restart;
  end;
end;

procedure SetTimer(Control: TWinControl; Id, Interval: Integer; Reserved: TObject);
var
  Timer: TTimerOfWindow;
begin
  KillTimer(Control, Id);
  Timer := TTimerOfWindow.Create;
  Timer.Control := Control;
  Timer.Id := Id;
  Timer.Interval := window.setInterval(
    procedure
    begin
      Control.Perform(WM_TIMER, Id, 0);
    end, Interval);
  Timers.Add(Timer);
end;

procedure KillTimer(Control: TWinControl; Id: Integer);
var
  I: Integer;
  Timer: TTimerOfWindow;
begin
  for I := Timers.Count - 1 downto 0 do
  begin
    Timer := TTimerOfWindow(Timers[I]);
    if (Timer.Control = Control) and (Timer.Id = Id) then
    begin
      window.clearInterval(Timer.Interval);
      Timers.Delete(I);
    end;
  end;
end;

procedure GetCursorPos(out P: TPoint);
begin
  P := MousePlace;
end;

procedure PostMessage(Control: TWinControl; Msg, W, L: Integer);
begin
  window.setTimeout(
    procedure
    begin
      Control.Perform(Msg, W, L);
    end, 0);
end;

{ Film and sound }

destructor TMediaPlayer.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TMediaPlayer.Open;
begin
  if not FileExists(FileName) then
    raise Exception.Create('No film ' + FileName);
  Close;
  FFilm := Host.film(PlainName(FileName));
  Films.Add(Self);
  FMode := mpStopped;
end;

procedure TMediaPlayer.Ended;
begin
  if FMode = mpPlaying then
  begin
    FMode := mpStopped;
    if Notify then
      Fire(FOnNotify, Self);
  end;
end;

procedure TMediaPlayer.Play;
begin
  if FFilm = nil then
    Exit;
  FMode := mpPlaying;
  asm
    this.FFilm.onended = rtl.createCallback(this, "Ended");
  end;
  FFilm.play;
end;

procedure TMediaPlayer.Stop;
begin
  if FFilm <> nil then
    FFilm.stop;
  Ended;
end;

procedure TMediaPlayer.Rewind;
begin
end;

procedure TMediaPlayer.Close;
begin
  if FFilm <> nil then
    FFilm.close;
  Films.Remove(Self);
  FFilm := nil;
  FMode := mpNotReady;
end;

procedure TMediaPlayer.PaintTo(Context: HDC);
begin
end;

procedure TDaviWave.LoadFromFile(AFileName: string);
begin
  Bytes := Host.read(PlainName(AFileName));
end;

var
  PlayedWave: THostSound; // sndPlaySound has one at a time

procedure TDaviWavPlayer.Play;
begin
  if PlayedWave <> nil then
    PlayedWave.stop;
  PlayedWave := nil;
  if Bytes = nil then // the wheel has an empty one
    Exit;
  PlayedWave := Host.sound(Bytes);
  PlayedWave.play(False);
end;

function CreateWaveBuffer(Wave: TDaviWave): IDirectSoundBuffer;
begin
  Result := IDirectSoundBuffer.Create;
  Result.FSound := Host.sound(Wave.Bytes);
end;

destructor IDirectSoundBuffer.Destroy;
begin
  Stop;
  inherited Destroy;
end;

procedure IDirectSoundBuffer.Play(Reserved, Priority, Flags: Integer);
begin
  FSound.play(Flags and DSBPLAY_LOOPING <> 0);
end;

procedure IDirectSoundBuffer.Stop;
begin
  FSound.stop;
end;

procedure IDirectSoundBuffer.SetVolume(Value: Integer);
begin
  FSound.volume(Value);
end;

procedure IDirectSoundBuffer.GetStatus(out Status: LongWord);
begin
  Status := 0;
  if FSound.playing then
    Status := DSBSTATUS_PLAYING;
end;

constructor TDaviEmbeddedFont.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FFont := TFont.Create;
end;

procedure TDaviEmbeddedFont.SetFaceName(Value: string);
begin
  FFaceName := Value;
  FFont.Name := Value;
end;

{ Forms. Host.forms has what Delphi stores in the program, by the upper case name of the class. }

type
  TNode = class external name 'Object' (TJSObject)
    c, n: string;
    h: Integer;
    p: TJSArray;
    k: TJSArray;
  end;

function FindClassByName(const Name: string): TComponentClass; assembler;
asm
  for (var unit in pas) {
    var found = pas[unit][Name] || pas[unit].$impl && pas[unit].$impl[Name];
    if (found && found.$create) return found;
  }
  throw new Error("no class " + Name);
end;

{ The name of a field or method as the source writes it. }
function Member(Obj: TObject; const Name: string): string; assembler;
asm
  if (Name in Obj) return Name;
  var wanted = Name.toLowerCase();
  for (var key in Obj) if (key.toLowerCase() === wanted) return key;
  return "";
end;

procedure SetMember(Obj: TObject; const Name: string; Value: JSValue); assembler;
asm
  var key = $impl.Member(Obj, Name);
  if (key) Obj[key] = Value;
end;

function MethodOf(Obj: TObject; const Name: string): JSValue; assembler;
asm
  var key = $impl.Member(Obj, Name);
  if (!key) throw new Error(Obj.$classname + " has no " + Name);
  return rtl.createCallback(Obj, key);
end;

function Identifier(const Name: string): Integer; assembler;
asm
  if (Name in $mod) return $mod[Name];
  return null;
end;

function FieldOf(Value: JSValue; const Name: string): JSValue; assembler;
asm
  return Value !== null && typeof Value === "object" && Name in Value ? Value[Name] : undefined;
end;

function SetOf(Info: TTypeInfo; Names: JSValue): JSValue; assembler;
asm
  var result = {};
  Names.forEach(function (name) { result[Info.comptype.enumtype[name]] = true; });
  return result;
end;

procedure SetBinary(Obj: TObject; const Name: string; Bytes: TJSUint8Array);
begin
  if Obj is TDaviLinkedDIB then
    TDaviLinkedDIB(Obj).FDIB.LoadFromBytes(Bytes)
  else if Obj is TPicture then
    TPicture(Obj).Bitmap.LoadFromBytes(Bytes)
  else if Obj is TGraphic then
    TGraphic(Obj).LoadFromBytes(Bytes)
  else if Obj is TDaviWave then
    TDaviWave(Obj).Bytes := Bytes
  else if Obj is TDaviEmbeddedFont then
    Host.font(TDaviEmbeddedFont(Obj).FaceName, Bytes)
  else
    raise Exception.Create('No place for ' + Obj.ClassName + '.' + Name);
end;

procedure SetStored(Root, Obj: TObject; Path: string; Value: JSValue; Links: TJSArray);
var
  Dot: Integer;
  Info: TTypeMemberProperty;
  Ident: JSValue;
begin
  Dot := Pos('.', Path);
  while Dot > 0 do
  begin
    Obj := GetObjectProp(Obj, Copy(Path, 1, Dot - 1));
    Path := Copy(Path, Dot + 1, Length(Path));
    Dot := Pos('.', Path);
  end;
  if isNull(Value) then
    Exit;
  if isDefined(FieldOf(Value, 'b')) then
  begin
    SetBinary(Obj, Path, Host.asset(string(FieldOf(Value, 'b'))));
    Exit;
  end;
  Info := GetPropInfo(Obj, Path);
  if Info = nil then
    Exit; // of the designer, or of something that a page does not have
  Ident := FieldOf(Value, 'i');
  if isDefined(Ident) then
    case Info.TypeInfo.Kind of
      tkMethod: SetJSValueProp(Obj, Info, MethodOf(Root, string(Ident)));
      tkEnumeration: SetEnumProp(Obj, Info, string(Ident));
      tkClass: Links.push(TJSArray._of(Obj, Path, Ident));
    else
      SetJSValueProp(Obj, Info, Identifier(string(Ident)));
    end
  else if isDefined(FieldOf(Value, 's')) then
    SetJSValueProp(Obj, Info, SetOf(Info.TypeInfo, FieldOf(Value, 's')))
  else
    SetJSValueProp(Obj, Info, Value);
end;

{ A picture definition may belong to the data module: "Data.defBtn". }
function FindLinked(Root: TComponent; const Name: string): TComponent;
var
  Dot, I: Integer;
begin
  Dot := Pos('.', Name);
  if Dot = 0 then
    Exit(Root.FindComponent(Name));
  Result := nil;
  for I := 0 to Application.ComponentCount - 1 do
    if SameText(Application.Components[I].Name, Copy(Name, 1, Dot - 1)) then
      Result := Application.Components[I].FindComponent(Copy(Name, Dot + 1, Length(Name)));
end;

procedure LoadNode(Root, Component: TComponent; Parent: TWinControl; Node: TNode; Links: TJSArray);
var
  Prop, Child: JSValue;
  Sub: TComponent;
begin
  for Prop in Node.p do
    SetStored(Root, Component, string(TJSArray(Prop)[0]), TJSArray(Prop)[1], Links);
  for Child in Node.k do
  begin
    Sub := nil;
    if TNode(Child).h = 1 then
      Sub := Root.FindComponent(TNode(Child).n);
    if Sub = nil then
    begin
      Sub := FindClassByName(TNode(Child).c).Create(Root);
      Sub.Name := TNode(Child).n;
      SetMember(Root, Sub.Name, Sub);
      if (Sub is TControl) and (Parent <> nil) then
      begin
        TControl(Sub).Parent := Parent;
        // until the form says otherwise: ParentFont and ParentColor
        TControl(Sub).Font := Parent.Font;
        if (Sub is TLabel) or (Sub is TPanel) then
          TControl(Sub).Color := Parent.Color;
      end;
    end;
    if Sub is TWinControl then
      LoadNode(Root, Sub, TWinControl(Sub), TNode(Child), Links)
    else
      LoadNode(Root, Sub, nil, TNode(Child), Links);
  end;
end;

procedure LoadForm(Root: TComponent);
var
  Links: TJSArray;
  Link: JSValue;
  Chain: TList;
  AClass: TClass;
  I: Integer;
  Parent: TWinControl;
begin
  Links := TJSArray.new;
  Chain := TList.Create;
  AClass := Root.ClassType;
  while AClass <> nil do
  begin
    if Host.forms.hasOwnProperty(UpperCase(AClass.ClassName)) then
      Chain.Insert(0, AClass.ClassName);
    AClass := AClass.ClassParent;
  end;
  Parent := nil;
  if Root is TWinControl then
    Parent := TWinControl(Root);
  Root.Name := TNode(Host.forms[UpperCase(Root.ClassName)]).n;
  for I := 0 to Chain.Count - 1 do
    LoadNode(Root, Root, Parent, TNode(Host.forms[UpperCase(string(Chain[I]))]), Links);
  for Link in Links do
    SetObjectProp(TObject(TJSArray(Link)[0]), string(TJSArray(Link)[1]),
      FindLinked(Root, string(TJSArray(Link)[2])));
end;

constructor TForm.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FVisible := False;
  LoadForm(Self);
  Loaded;
end;

procedure TForm.Loaded;
begin
  inherited Loaded;
end;

procedure TForm.AfterConstruction;
begin
  inherited AfterConstruction;
  Fire(FOnCreate, Self);
end;

destructor TForm.Destroy;
begin
  if Assigned(FOnDestroy) then
    FOnDestroy(Self);
  Modals.Remove(Self);
  inherited Destroy;
end;

procedure TForm.VisibleChanging;
begin
  if not FVisible then
  begin
    Fire(FOnHide, Self);
    Exit;
  end;
  if FPosition = poScreenCenter then
    SetBounds((Screen.Width - Width) div 2, (Screen.Height - Height) div 2, Width, Height);
  Fire(FOnShow, Self);
  if not FActivated then
  begin
    FActivated := True;
    Fire(FOnActivate, Self);
  end;
end;

procedure TForm.PaintSelf(Context: HDC);
begin
  Context.fillStyle := ColorCSS(Color);
  Context.fillRect(0, 0, Width, Height);
end;

function TForm.GetActiveControl: TWinControl;
begin
  if Inside(FocusedControl, Self) then
    Result := FocusedControl
  else
    Result := FActiveControl;
end;

procedure TForm.SetActiveControl(Value: TWinControl);
begin
  FActiveControl := Value;
  if Showing and (Value <> nil) then
    Value.SetFocus;
end;

procedure TForm.SetModalResult(Value: TModalResult);
begin
  FModalResult := Value;
  if (Value <> mrNone) and (FModalDone <> nil) then
    Close;
end;

procedure TForm.Close;
var
  Action: TCloseAction;
  Done: TJSPromiseResolver;
begin
  Action := caHide;
  if Assigned(FOnClose) then
    FOnClose(Self, Action);
  if FModalDone <> nil then
  begin
    Done := FModalDone;
    FModalDone := nil;
    if FModalResult = mrNone then
      FModalResult := mrCancel;
    Visible := False;
    Modals.Remove(Self);
    Done(FModalResult);
  end
  else
    Visible := False;
end;

function TForm.ShowModal: TModalResult; async;
var
  Before: TWinControl;
  Order: TFPList;
begin
  Before := FocusedControl;
  FModalResult := mrNone;
  Modals.Add(Self);
  if UnderMouse <> nil then
    UnderMouse.Perform(CM_MOUSELEAVE, 0, 0);
  UnderMouse := nil;
  Visible := True;
  if not Inside(FocusedControl, Self) then
    if FActiveControl <> nil then
      FActiveControl.SetFocus
    else
    begin
      Order := TabOrderOf(Self);
      if Order.Count > 0 then
        TWinControl(Order[0]).SetFocus;
    end;
  Result := await(TModalResult, TJSPromise.new(
    procedure(Resolve, Reject: TJSPromiseResolver)
    begin
      FModalDone := Resolve;
    end));
  if (Before = nil) or not Inside(Before, TopForm) then
    Before := TopForm.FActiveControl;
  if Inside(FocusedControl, Self) then
    LoseFocus;
  if Before <> nil then
    Before.SetFocus;
end;

procedure TForm.Release;
begin
  window.setTimeout(
    procedure
    begin
      Free;
    end, 0);
end;

constructor TDataModule.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  LoadForm(Self);
end;

procedure TDataModule.Finish;
begin
  Fire(FOnDestroy, Self);
end;

{ TApplication }

procedure TApplication.HelpContext(Topic: Integer);
begin
  Host.help(Topic);
end;

procedure TApplication.Terminate;
begin
  if FOver then
    Exit;
  FOver := True;
  window.setTimeout(
    procedure
    begin
      try
        if Assigned(OnFinish) then
          OnFinish(Self);
      except
        on E: TObject do
          Host.error(E);
      end;
      Host.exit;
    end, 0);
end;

{ TIniFile }

constructor TIniFile.Create(AFileName: string);
var
  Bytes: TJSUint8Array;
begin
  FFileName := AFileName;
  FLines := TStringList.Create;
  Bytes := Host.read(PlainName(AFileName));
  if Bytes <> nil then
    FLines.Text := TextOf(Bytes);
end;

destructor TIniFile.Destroy;
begin
  if FChanged then
    Host.write(PlainName(FFileName), BytesOf(FLines.Text));
  FLines.Free;
  inherited Destroy;
end;

function TIniFile.FindSection(const Section: string): Integer;
var
  I: Integer;
begin
  for I := 0 to FLines.Count - 1 do
    if SameText(Trim(FLines[I]), '[' + Section + ']') then
      Exit(I);
  Result := -1;
end;

function TIniFile.FindKey(const Section, Ident: string): Integer;
var
  I: Integer;
  Line: string;
begin
  I := FindSection(Section);
  Result := -1;
  if I < 0 then
    Exit;
  for I := I + 1 to FLines.Count - 1 do
  begin
    Line := Trim(FLines[I]);
    if Copy(Line, 1, 1) = '[' then
      Exit;
    if (Pos('=', Line) > 0) and SameText(Trim(Copy(Line, 1, Pos('=', Line) - 1)), Trim(Ident)) then
      Exit(I);
  end;
end;

function TIniFile.ReadString(const Section, Ident, Default: string): string;
var
  I: Integer;
begin
  I := FindKey(Section, Ident);
  if I < 0 then
    Exit(Default);
  Result := Trim(Copy(FLines[I], Pos('=', FLines[I]) + 1, Length(FLines[I])));
  // Windows takes away one pair of quotes
  if (Length(Result) > 1) and (Result[1] in ['"', '''']) and (Result[Length(Result)] = Result[1]) then
    Result := Copy(Result, 2, Length(Result) - 2);
end;

function TIniFile.ReadInteger(const Section, Ident: string; Default: Longint): Longint;
var
  S: string;
begin
  S := ReadString(Section, Ident, '');
  if LowerCase(Copy(S, 1, 2)) = '0x' then
    S := '$' + Copy(S, 3, Length(S));
  Result := StrToIntDef(S, Default);
end;

function TIniFile.ReadBool(const Section, Ident: string; Default: Boolean): Boolean;
begin
  Result := ReadInteger(Section, Ident, Ord(Default)) <> 0;
end;

procedure TIniFile.WriteString(const Section, Ident, Value: string);
var
  I: Integer;
begin
  FChanged := True;
  I := FindKey(Section, Ident);
  if I >= 0 then
    FLines[I] := Copy(FLines[I], 1, Pos('=', FLines[I])) + Value
  else
  begin
    I := FindSection(Section);
    if I < 0 then
      I := FLines.Add('[' + Section + ']');
    FLines.Insert(I + 1, Ident + '=' + Value);
  end;
end;

procedure TIniFile.WriteInteger(const Section, Ident: string; Value: Longint);
begin
  WriteString(Section, Ident, IntToStr(Value));
end;

procedure TIniFile.WriteBool(const Section, Ident: string; Value: Boolean);
begin
  WriteInteger(Section, Ident, Ord(Value));
end;

function TIniFile.SectionExists(const Section: string): Boolean;
begin
  Result := FindSection(Section) >= 0;
end;

function TIniFile.ValueExists(const Section, Ident: string): Boolean;
begin
  Result := FindKey(Section, Ident) >= 0;
end;

{ TFileStream }

constructor TFileStream.Create(AFileName: string; Mode: Integer);
begin
  FName := PlainName(AFileName);
  FWriting := Mode = fmCreate;
  if FWriting then
    FBytes := TJSUint8Array.new(0)
  else
    FBytes := Host.read(FName);
  if FBytes = nil then
    raise Exception.Create('No file ' + FName);
end;

destructor TFileStream.Destroy;
begin
  if FWriting then
    Host.write(FName, FBytes);
  inherited Destroy;
end;

function TFileStream.Next(Count: Integer): Integer;
var
  Longer: TJSUint8Array;
begin
  Result := FPosition;
  Inc(FPosition, Count);
  if FPosition <= FBytes.length then
    Exit;
  if not FWriting then
    raise Exception.Create(FName + ' is too short');
  Longer := TJSUint8Array.new(FPosition);
  Longer._set(FBytes);
  FBytes := Longer;
end;

function TFileStream.GetInteger: Integer;
var
  At: Integer;
begin
  At := Next(4);
  Result := TJSDataView.new(FBytes.buffer, FBytes.byteOffset).getInt32(At, True);
end;

procedure TFileStream.PutInteger(Value: Integer);
var
  At: Integer;
begin
  At := Next(4);
  TJSDataView.new(FBytes.buffer, FBytes.byteOffset).setInt32(At, Value, True);
end;

function TFileStream.GetBoolean: Boolean;
begin
  Result := FBytes[Next(1)] <> 0;
end;

procedure TFileStream.PutBoolean(Value: Boolean);
var
  At: Integer;
begin
  At := Next(1);
  FBytes[At] := Ord(Value);
end;

{ A name is a byte with the length and 32 letters. }
function TFileStream.GetName: string;
var
  At: Integer;
begin
  At := Next(33);
  Result := TextOf(FBytes.subarray(At + 1, At + 1 + Min(FBytes[At], 32)));
end;

procedure TFileStream.PutName(const Value: string);
var
  At: Integer;
  Letters: TJSUint8Array;
begin
  Letters := BytesOf(Copy(Value, 1, 32));
  At := Next(33);
  FBytes[At] := Letters.length;
  FBytes._set(Letters, At + 1);
end;

{ TMenuForPage }

procedure TMenuForPage.Paint(Context: HDC; Scale: Double);
var
  I: Integer;

  procedure PaintForm(Form: TForm);
  begin
    if not Form.Visible then
      Exit;
    Context.save;
    Context.setTransform(Scale, 0, 0, Scale, Form.Left * Scale, Form.Top * Scale);
    Form.PaintTo(Context);
    Context.restore;
  end;

begin
  if Application.MainForm <> nil then
    PaintForm(Application.MainForm);
  for I := 0 to Modals.Count - 1 do
    PaintForm(TForm(Modals[I]));
end;

function ControlAt(Parent: TWinControl; X, Y: Integer): TControl;

  function Look(Windows: Boolean): TControl;
  var
    I: Integer;
    Child: TControl;
  begin
    Result := nil;
    for I := Parent.ControlCount - 1 downto 0 do
    begin
      Child := Parent.Controls[I];
      if ((Child is TWinControl) = Windows) and Child.Hit(X - Child.Left, Y - Child.Top) then
      begin
        if Windows then
          Result := ControlAt(TWinControl(Child), X - Child.Left, Y - Child.Top)
        else
          Result := Child;
        Exit;
      end;
    end;
  end;

begin
  Result := Look(True);
  if Result = nil then
    Result := Look(False);
  if Result = nil then
    Result := Parent;
end;

procedure TMenuForPage.Mouse(Kind: string; X, Y: Integer);
var
  Control: TControl;
  Shift: TShiftState;
  P: TPoint;
  Click: Boolean;
begin
  if Application.FOver or (TopForm = nil) then
    Exit;
  MousePlace := Point(X, Y);
  Control := Captured;
  Click := False;
  if Control = nil then
    Control := ControlAt(TopForm, X - TopForm.Left, Y - TopForm.Top);
  if Kind = 'leave' then
    Control := nil;
  // a button counts as left while the mouse is dragged off it
  if (Captured <> nil) and (Kind <> 'leave') then
  begin
    P := Captured.ScreenToClient(MousePlace);
    if not Captured.Hit(P.X, P.Y) then
      Control := nil;
  end;
  if Control <> UnderMouse then
  begin
    if UnderMouse <> nil then
      UnderMouse.Perform(CM_MOUSELEAVE, 0, 0);
    UnderMouse := Control;
    if UnderMouse <> nil then
      UnderMouse.Perform(CM_MOUSEENTER, 0, 0);
  end;
  if Captured <> nil then
    Control := Captured;
  if Control = nil then
    Exit;
  P := Control.ScreenToClient(MousePlace);
  Shift := [];
  if (Captured <> nil) or (Kind = 'down') then
    Shift := [ssLeft];
  if Kind = 'down' then
  begin
    Captured := Control;
    Control.MouseDown(mbLeft, Shift, P.X, P.Y);
  end
  else if Kind = 'up' then
  begin
    Click := (Captured <> nil) and not (Control is TWinControl) and Control.Hit(P.X, P.Y);
    Captured := nil;
    Control.MouseUp(mbLeft, [], P.X, P.Y);
    if Click then
      Control.Click;
  end
  else
    Control.MouseMove(Shift, P.X, P.Y);
end;

procedure TMenuForPage.Key(Code: Integer; Down: Boolean);
var
  Form, Keys: TForm;
  Order: TFPList;
  Control, Focused: TControl;
  Key: Word;
  I, Step: Integer;

  function ButtonWith(Parent: TWinControl; ForCancel: Boolean): TButton;
  var
    J: Integer;
  begin
    Result := nil;
    for J := 0 to Parent.ControlCount - 1 do
      if (Result = nil) and (Parent.Controls[J] is TWinControl) and Parent.Controls[J].Visible and
        Parent.Controls[J].Enabled then
        if (Parent.Controls[J] is TButton) and ((ForCancel and TButton(Parent.Controls[J]).FCancel) or
          (not ForCancel and TButton(Parent.Controls[J]).FDefault)) then
          Result := TButton(Parent.Controls[J])
        else
          Result := ButtonWith(TWinControl(Parent.Controls[J]), ForCancel);
  end;

begin
  Form := TopForm;
  if Application.FOver or (Form = nil) then
    Exit;
  Key := Code;
  if not Down then
  begin
    if FocusedControl <> nil then
      FocusedControl.KeyUp(Key);
    Exit;
  end;
  // the form around the focused control that wants the keys first
  Focused := FocusedControl;
  Control := Focused;
  while Control <> nil do
  begin
    if Control is TForm then
    begin
      Keys := TForm(Control);
      if (Keys.FKeyPreview or (Keys = FocusedControl)) and Assigned(Keys.FOnKeyDown) then
      begin
        Keys.FOnKeyDown(Keys, Key, []);
        // a key that went to another screen is not for that screen too
        if Keys.WantsAllKeys or (TopForm <> Form) or (FocusedControl <> Focused) then
          Exit;
      end;
    end;
    Control := Control.Parent;
  end;
  if (FocusedControl = nil) or not Inside(FocusedControl, Form) then
    LoseFocus;
  if FocusedControl <> nil then
  begin
    FocusedControl.KeyDown(Key, []);
    if (Key in [VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN]) and (FocusedControl.WantsArrows or
      (FocusedControl is TEdit)) then
      Exit;
  end;
  Step := 0;
  case Key of
    VK_TAB, VK_RIGHT, VK_DOWN: Step := 1;
    VK_LEFT, VK_UP: Step := -1;
    VK_RETURN:
      if FocusedControl is TButton then
        TButton(FocusedControl).Click
      else if ButtonWith(Form, False) <> nil then
        ButtonWith(Form, False).Click;
    VK_ESCAPE:
      if ButtonWith(Form, True) <> nil then
        ButtonWith(Form, True).Click;
  end;
  if Step = 0 then
    Exit;
  Order := TabOrderOf(Form);
  if Order.Count = 0 then
    Exit;
  I := Order.IndexOf(FocusedControl);
  if I < 0 then
    I := 0
  else
    I := (I + Step + Order.Count) mod Order.Count;
  TWinControl(Order[I]).SetFocus;
end;

{ Every place that can be chosen, for a controller: [name, x, y, width, height, has the focus]. }
function TMenuForPage.Targets: TJSArray;
var
  Order: TFPList;
  I: Integer;
  Control: TWinControl;
begin
  Result := TJSArray.new;
  Order := TabOrderOf(TopForm);
  for I := 0 to Order.Count - 1 do
  begin
    Control := TWinControl(Order[I]);
    Result.push(TJSArray._of(Control.Name, Control.Origin.X, Control.Origin.Y, Control.Width, Control.Height,
      Control.Focused));
  end;
end;

procedure TMenuForPage.Typed(Control: TEdit; Value: string);
begin
  Control.Typed(Value);
end;

{ The original saves when it ends; a page can be closed at any moment. }
procedure TMenuForPage.Save;
begin
  if Assigned(OnSave) then
    OnSave(Self);
end;

initialization
  Films := TList.Create;
  Modals := TList.Create;
  Timers := TList.Create;
  Screen := TScreen.Create;
  Screen.Width := 800;
  Screen.Height := 600;
  Application := TApplication.Create(nil);
  Application.ExeName := 'Menu.exe';
  ForPage := TMenuForPage.Create;
end.

// 中央編集領域のキャンバス表示を担当する。
// 論理サイズと画面上の拡大率を分離し、描画にはDirect2Dを優先して使用する。
unit ScreenLayoutCanvas;

interface

uses
  System.Classes, System.SysUtils, System.Types, Winapi.Messages,
  Winapi.Windows, Vcl.Controls, Vcl.Direct2D, Vcl.ExtCtrls, Vcl.Forms,
  Vcl.Graphics,
  ScreenLayoutCanvasInteraction,
  ScreenLayoutDocument, ScreenLayoutEditHistory,
  ScreenLayoutEditorState, ScreenLayoutFilterInteraction,
  ScreenLayoutGradientInteraction,
  ScreenLayoutTextureInteraction,
  ScreenLayoutGroupInteraction,
  ScreenLayoutTransformInteraction,
  ScreenLayoutProjectiveTransform,
  ScreenLayoutPaintStyles,
  ScreenLayoutSelectionGeometry,
  ScreenLayoutShapeCreation, ScreenLayoutPlacementPreview, ScreenLayoutCanvasRenderCache,
  ScreenLayoutTextEditing, ScreenLayoutTextEditOverlay,
  WindowsImeController;

type
  TScreenLayoutObjectContextMenuEvent = procedure(Sender: TObject;
    const ScreenPoint: TPoint;
    const LayerIndices: TArray<Integer>) of object;

  TVectArtCanvasControl = class(TCustomControl)
  private
    FCanvasBounds: TRect;
    FDirect2DEnabled: Boolean;
    FDocument: TVectArtDocument;
    FEditorState: TVectArtEditorState;
    FFilterInteraction: TScreenLayoutFilterInteraction;
    FGradientInteraction: TScreenLayoutGradientInteraction;
    FTextureInteraction: TScreenLayoutTextureInteraction; // 画像の配置ハンドルとUndo操作。
    FGroupDrag: TScreenLayoutGroupDrag;
    FTransformInteraction: TScreenLayoutTransformInteraction;
    FInteraction: TVectArtCanvasInteraction;
    FImeState: TWindowsImeState;
    FOnObjectContextMenu: TScreenLayoutObjectContextMenuEvent;
    FPenPointerActive: Boolean;
    FPenPressure: Single;
    FPenPressureAvailable: Boolean;
    FPointerInside: Boolean;
    FPointerPosition: TPoint;
    FReferenceBackground: TBitmap;
    FReferenceBackgroundToken: string; // 参照背景だけの更新もAIの配置案から検出する。
    FPlacementPreview: TScreenLayoutPlacementPreview; // 確定前の塗り図形画像を所有する。
    FRenderCache: TScreenLayoutCanvasRenderCache; // 文書画像、移動プレビュー、ズーム再利用を所有する。
    FShapeCreation: TVectArtShapeCreation;
    FSkipTextDblClick: Boolean;
    FTextBeforeSelection: TArray<Integer>;
    FTextBuffer: string;
    FTextCaretIndex: Integer;
    FTextPreferredCaretX: Single;
    FTextSelectionAnchor: Integer;
    FTextCompositionActive: Boolean;
    FTextCompositionCursor: Integer;
    FTextCompositionText: string;
    FTextDragActive: Boolean;
    FTextDragCurrent: TPoint;
    FTextDragStart: TPoint;
    FTextEditing: Boolean;
    FTextEditor: TScreenLayoutImeEdit;
    FTextEnding: Boolean;
    FTextGuideBounds: TRectF;
    FTextLayerIndex: Integer;
    FTextLayer: TScreenLayoutTextLayer; // 編集中のトップレベルまたは開いたグループ内文字。所有しない。
    FTextInputOutlineColor: TColor;
    FTextAutoExpandWidth: Boolean;
    FTextNewLayer: Boolean;
    FTextNewPathLayer: Boolean;
    FTextOriginalData: TScreenLayoutTextData;
    FPanning: Boolean;
    FPanOffset: TPointF;
    FPanStartMouse: TPoint;
    FPanStartOffset: TPointF;
    FViewZoom: Single;
    FZoom: Single;
    FZoomPreviewActive: Boolean;
    FZoomRenderTimer: TTimer;
    procedure CalculateCanvasBounds;
    procedure ConfigureInteraction;
    function EditingTextPath: Boolean;
    procedure EndPan;
    procedure PaintDirect2D;
    procedure PaintGDI;
    procedure SetDocument(const Value: TVectArtDocument);
    procedure SetEditorState(const Value: TVectArtEditorState);
    procedure SyncSelectedPathVertexMode;
    function ToScreenX(Value: Single): Integer;
    function ToScreenY(Value: Single): Integer;
    function GetEditHistory: TVectArtEditHistory;
    function HasReferenceBackground: Boolean;
    procedure BeginMovePreview;
    procedure EndMovePreview;
    procedure UpdateRenderedDocument;
    procedure SetEditHistory(const Value: TVectArtEditHistory);
    procedure BeginExistingTextEdit(Index: Integer);
    procedure BeginExistingTextLayerEdit(Layer: TScreenLayoutTextLayer;
      Index: Integer);
    function EditingTextLayer: TScreenLayoutTextLayer;
    procedure BeginCreatedTextPathEdit;
    procedure BeginNewTextEdit(const GuideBounds: TRectF;
      AutoExpandWidth: Boolean);
    procedure BeginNewTextPathEdit(Index: Integer;
      const BeforeSelection: TArray<Integer>);
    function TextEditOverlayState: TScreenLayoutTextEditOverlayState;
    procedure DrawTextEditingOverlay(ACanvas: TCanvas);
    procedure DrawTextEditingOverlayDirect2D(ACanvas: TDirect2DCanvas);
    procedure DrawSnapGuides(ACanvas: TCanvas); overload;
    procedure DrawSnapGuides(ACanvas: TDirect2DCanvas); overload;
    procedure FinishTextEdit(Cancel: Boolean;
      RestoreCanvasFocus: Boolean = True);
    procedure FinishTextEditAndSelect(RestoreCanvasFocus: Boolean);
    procedure TextEditorCommittedText(Sender: TObject; const Text: string);
    procedure TextEditorComposition(Sender: TObject; const Text: string;
      CursorPosition: Integer; Active: Boolean);
    procedure TextEditorExit(Sender: TObject);
    procedure TextEditorKeyDown(Sender: TObject; var Key: Word;
      Shift: TShiftState);
    procedure MoveTextCaretVertical(Direction: Integer;
      ExtendSelection: Boolean);
    procedure SetTextCaretFromClientPoint(X, Y: Integer;
      ExtendSelection: Boolean);
    procedure UpdateTextEditorBackground;
    procedure UpdateTextEditorBounds;
    procedure UpdateTextLayerFromBuffer;
    procedure ZoomRenderTimerTick(Sender: TObject);
    procedure CMMouseLeave(var Message: TMessage); message CM_MOUSELEAVE;
    function StrokeWidthCursorVisible: Boolean;
    function StrokeWidthCursorDiameter: Single;
    procedure UpdatePenPressure(MessageId: Cardinal; WParam: WPARAM);
  protected
    procedure DblClick; override;
    function DoMouseWheel(Shift: TShiftState; WheelDelta: Integer;
      MousePos: TPoint): Boolean; override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
    procedure MouseDown(Button: TMouseButton; Shift: TShiftState;
      X, Y: Integer); override;
    procedure MouseMove(Shift: TShiftState; X, Y: Integer); override;
    procedure MouseUp(Button: TMouseButton; Shift: TShiftState;
      X, Y: Integer); override;
    procedure Paint; override;
    procedure Resize; override;
    procedure WndProc(var Message: TMessage); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    // 外部ホストのRGBA8画像をDocumentに含めない参照背景として設定する。
    procedure SetReferenceBackgroundRgba(const Pixels: TBytes;
      Width, Height: Integer);
    // 呼出側所有のBitmapへ参照背景を複写する。背景なしなら空画像にする。
    procedure CopyReferenceBackground(Target: TBitmap);
    property ReferenceBackgroundToken: string read FReferenceBackgroundToken;
    // コントロール座標が用紙内なら、中央原点の文書座標へ変換する。
    function TryClientPointToLogical(const ClientPoint: TPoint;
      out LogicalPoint: TPointF): Boolean;
    // パス編集モードの現在種別を、選択中アンカーへ適用する。
    function ApplyPathVertexModeToSelection: Boolean;
    // 変形ドラッグ中はホスト側ショートカットによる対象の変更を抑止する。
    function TransformDragging: Boolean;
    // 変形前の状態へ戻してマウスキャプチャを解放する。
    procedure CancelTransformDrag;
    // 文字入力中はホスト側のオブジェクト編集ショートカットを抑止する。
    property TextEditing: Boolean read FTextEditing;
    property CanvasBounds: TRect read FCanvasBounds;
    property Document: TVectArtDocument read FDocument write SetDocument;
    property EditHistory: TVectArtEditHistory read GetEditHistory
      write SetEditHistory;
    property EditorState: TVectArtEditorState read FEditorState
      write SetEditorState;
    // オブジェクト上の未処理右クリックを、画面座標でホストへ通知する。
    property OnObjectContextMenu: TScreenLayoutObjectContextMenuEvent
      read FOnObjectContextMenu write FOnObjectContextMenu;
    property Zoom: Single read FZoom;
  end;

const
  DESIGN_CANVAS_WIDTH  = DEFAULT_CANVAS_WIDTH;
  DESIGN_CANVAS_HEIGHT = DEFAULT_CANVAS_HEIGHT;

implementation

uses
  System.Math, System.Skia, System.UITypes, Winapi.D2D1, Vcl.Clipbrd,
  ScreenLayoutCanvasGuides, ScreenLayoutCanvasPreview,
  ScreenLayoutContextMenuInteraction,
  ScreenLayoutEllipseGeometry, ScreenLayoutGeometry,
  ScreenLayoutGroupCommands,
  ScreenLayoutLayerGeometry,
  ScreenLayoutOverlayHandles,
  ScreenLayoutOverlayPrimitives,
  ScreenLayoutOverlayShapes,
  ScreenLayoutPathOperations,
  ScreenLayoutShapeOperations, ScreenLayoutTextCommands,
  ScreenLayoutTextGeometry, ScreenLayoutTextPathGeometry,
  ScreenLayoutLayerNaming, ScreenLayoutSnapGeometry;

const
  CANVAS_MARGIN         = 32;
  CANVAS_SHADOW_OFFSET  = 6;
  COLOR_EDITOR_SURROUND = TColor($00484848); // 出力範囲外を背景色と区別する中間色。
  COLOR_CANVAS_SHADOW   = TColor($00070707);
  COLOR_ROTATION_MARK       = TColor($00008000); // ダブルクリックで0度へ戻せる回転。
  COLOR_ROTATION_BAKED_MARK = TColor($000080FF); // 座標へ焼き込むためリセット対象外の回転。
  COLOR_SELECTION       = clBlack;
  COLOR_OPEN_GROUP      = TColor($00D6A04A);
  COLOR_SNAP            = TColor($0048A8F8);
  COLOR_TRANSPARENT_A   = TColor($00D8D8D8);
  COLOR_TRANSPARENT_B   = TColor($00FFFFFF);
  TRANSPARENCY_CELL     = 16;
  MAX_VIEW_ZOOM         = 8.0;
  MIN_VIEW_ZOOM         = 0.25;
  VIEW_ZOOM_STEP        = 1.2;
  DEFAULT_TEXT_FONT_FAMILY = 'Yu Gothic UI';
  DEFAULT_TEXT_FONT_SIZE = 32.0;
  DEFAULT_TEXT_VALUE = 'Text';
  DEFAULT_TEXT_GUIDE_WIDTH = 320;
  DEFAULT_TEXT_GUIDE_HEIGHT = 80;
  TEXT_INPUT_EDIT_WIDTH = 4;
  // Falseにすると編集ビューの細線補正を一括で無効化する。
  ENABLE_THIN_STROKE_PREVIEW = True;
  MIN_PREVIEW_STROKE_WIDTH_PIXELS = 1.0;

procedure DrawPremultipliedBitmap(Target: TCanvas; const Bounds: TRect;
  Bitmap: Vcl.Graphics.TBitmap);
var
  Blend: BLENDFUNCTION;
begin
  if (Bitmap = nil) or (Bitmap.Width <= 0) or (Bitmap.Height <= 0) then
    Exit;
  Blend.BlendOp := AC_SRC_OVER;
  Blend.BlendFlags := 0;
  Blend.SourceConstantAlpha := 255;
  Blend.AlphaFormat := AC_SRC_ALPHA;
  AlphaBlend(Target.Handle, Bounds.Left, Bounds.Top,
    Bounds.Width, Bounds.Height, Bitmap.Canvas.Handle,
    0, 0, Bitmap.Width, Bitmap.Height, Blend);
end;

function HorizontalTextAlignmentOffset(
  Alignment: TScreenLayoutTextAlignment; LayoutWidth,
  LineWidth: Single): Single;
begin
  case Ord(Alignment) mod 3 of
    1: Result := (LayoutWidth - LineWidth) * 0.5;
    2: Result := LayoutWidth - LineWidth;
  else
    Result := 0;
  end;
end;

constructor TVectArtCanvasControl.Create(AOwner: TComponent);
var
  Token: TGUID;
begin
  inherited Create(AOwner);
  CreateGUID(Token);
  FReferenceBackgroundToken := GUIDToString(Token);
  Color := COLOR_EDITOR_SURROUND;
  ControlStyle := ControlStyle + [csOpaque];
  DoubleBuffered := True;
  FDirect2DEnabled := TDirect2DCanvas.Supported;
  FFilterInteraction := TScreenLayoutFilterInteraction.Create;
  FGradientInteraction := TScreenLayoutGradientInteraction.Create;
  FTextureInteraction := TScreenLayoutTextureInteraction.Create;
  FGroupDrag := TScreenLayoutGroupDrag.Create;
  FTransformInteraction := TScreenLayoutTransformInteraction.Create;
  FInteraction := TVectArtCanvasInteraction.Create;
  FReferenceBackground := Vcl.Graphics.TBitmap.Create;
  FReferenceBackground.PixelFormat := pf32bit;
  FRenderCache := TScreenLayoutCanvasRenderCache.Create;
  FPlacementPreview := TScreenLayoutPlacementPreview.Create;
  FZoomRenderTimer := TTimer.Create(Self);
  FZoomRenderTimer.Enabled := False;
  FZoomRenderTimer.Interval := 140;
  FZoomRenderTimer.OnTimer := ZoomRenderTimerTick;
  FShapeCreation := TVectArtShapeCreation.Create;
  FShapeCreation.DeferTextPathHistory := True;
  FTextEditor := TScreenLayoutImeEdit.Create(Self);
  FTextEditor.Parent := Self;
  FTextEditor.BorderStyle := bsNone;
  FTextEditor.Color := TColor($00303030);
  FTextInputOutlineColor := clWhite;
  FTextEditor.Ctl3D := False;
  FTextEditor.HideSelection := False;
  FTextEditor.TabStop := True;
  FTextEditor.Visible := False;
  FTextEditor.SetBounds(0, 0, 1, 1);
  FTextEditor.OnCommittedText := TextEditorCommittedText;
  FTextEditor.OnComposition := TextEditorComposition;
  FTextEditor.OnExit := TextEditorExit;
  FTextEditor.OnKeyDown := TextEditorKeyDown;
  FImeState := Default(TWindowsImeState);
  FPanOffset := TPointF.Zero;
  FViewZoom := 1.0;
  CalculateCanvasBounds;
end;

destructor TVectArtCanvasControl.Destroy;
begin
  FTextEditor.Free;
  FZoomRenderTimer.Free;
  FPlacementPreview.Free;
  FRenderCache.Free;
  FReferenceBackground.Free;
  FShapeCreation.Free;
  FGradientInteraction.Free;
  FTextureInteraction.Free;
  FFilterInteraction.Free;
  FGroupDrag.Free;
  FTransformInteraction.Free;
  FInteraction.Free;
  inherited Destroy;
end;

{$I ScreenLayoutCanvasTextEditSession.inc}

procedure TVectArtCanvasControl.BeginMovePreview;
var
  Height: Integer;
  LayerIndex: Integer;
  PreviewStrokeWidth: Single;
  Width: Integer;
begin
  EndMovePreview;
  if (FDocument = nil) or (FDocument.CanvasLayer = nil) or
    not (FInteraction.Moving or FTransformInteraction.Moving) then
    Exit;
  Width := Max(Min(FCanvasBounds.Width,
    FDocument.CanvasLayer.Width), 1);
  Height := Max(Min(FCanvasBounds.Height,
    FDocument.CanvasLayer.Height), 1);
  PreviewStrokeWidth := 0.0;
  if ENABLE_THIN_STROKE_PREVIEW and (FZoom > 0) then
    PreviewStrokeWidth := MIN_PREVIEW_STROKE_WIDTH_PIXELS / FZoom;
  LayerIndex := -1;
  if FDocument.SelectionCount = 1 then
    LayerIndex := FDocument.SelectedIndex;
  FRenderCache.BeginMove(FDocument, LayerIndex, Width, Height,
    PreviewStrokeWidth);
end;

procedure TVectArtCanvasControl.EndMovePreview;
begin
  FRenderCache.EndMove;
end;

procedure TVectArtCanvasControl.DrawSnapGuides(ACanvas: TCanvas);
var
  Guide: TScreenLayoutSnapGuide;
  Guides: TArray<TScreenLayoutSnapGuide>;
  TargetRect: TRect;
begin
  Guides := FInteraction.SnapGuides;
  for Guide in Guides do
  begin
    DrawOverlayLine(ACanvas,
      Point(ToScreenX(Guide.StartPoint.X), ToScreenY(Guide.StartPoint.Y)),
      Point(ToScreenX(Guide.EndPoint.X), ToScreenY(Guide.EndPoint.Y)),
      COLOR_SNAP, psDot);
    if Guide.HighlightTarget then
    begin
      TargetRect := Rect(ToScreenX(Guide.TargetBounds.Left),
        ToScreenY(Guide.TargetBounds.Top), ToScreenX(Guide.TargetBounds.Right),
        ToScreenY(Guide.TargetBounds.Bottom));
      DrawOverlayFrameRect(ACanvas, TargetRect, COLOR_SNAP, psDot);
    end;
  end;
  Guides := FGroupDrag.SnapGuides;
  for Guide in Guides do
  begin
    DrawOverlayLine(ACanvas,
      Point(ToScreenX(Guide.StartPoint.X), ToScreenY(Guide.StartPoint.Y)),
      Point(ToScreenX(Guide.EndPoint.X), ToScreenY(Guide.EndPoint.Y)),
      COLOR_SNAP, psDot);
    if Guide.HighlightTarget then
    begin
      TargetRect := Rect(ToScreenX(Guide.TargetBounds.Left),
        ToScreenY(Guide.TargetBounds.Top), ToScreenX(Guide.TargetBounds.Right),
        ToScreenY(Guide.TargetBounds.Bottom));
      DrawOverlayFrameRect(ACanvas, TargetRect, COLOR_SNAP, psDot);
    end;
  end;
  if not FShapeCreation.Active then
    Exit;
  Guides := FShapeCreation.SnapGuides;
  for Guide in Guides do
  begin
    DrawOverlayLine(ACanvas,
      Point(ToScreenX(Guide.StartPoint.X), ToScreenY(Guide.StartPoint.Y)),
      Point(ToScreenX(Guide.EndPoint.X), ToScreenY(Guide.EndPoint.Y)),
      COLOR_SNAP, psDot);
    if Guide.HighlightTarget then
    begin
      TargetRect := Rect(ToScreenX(Guide.TargetBounds.Left),
        ToScreenY(Guide.TargetBounds.Top), ToScreenX(Guide.TargetBounds.Right),
        ToScreenY(Guide.TargetBounds.Bottom));
      DrawOverlayFrameRect(ACanvas, TargetRect, COLOR_SNAP, psDot);
    end;
  end;
end;

procedure TVectArtCanvasControl.DrawSnapGuides(ACanvas: TDirect2DCanvas);
var
  Guide: TScreenLayoutSnapGuide;
  Guides: TArray<TScreenLayoutSnapGuide>;
  TargetRect: TRect;
begin
  Guides := FInteraction.SnapGuides;
  for Guide in Guides do
  begin
    DrawOverlayLine(ACanvas,
      Point(ToScreenX(Guide.StartPoint.X), ToScreenY(Guide.StartPoint.Y)),
      Point(ToScreenX(Guide.EndPoint.X), ToScreenY(Guide.EndPoint.Y)),
      COLOR_SNAP, psDot);
    if Guide.HighlightTarget then
    begin
      TargetRect := Rect(ToScreenX(Guide.TargetBounds.Left),
        ToScreenY(Guide.TargetBounds.Top), ToScreenX(Guide.TargetBounds.Right),
        ToScreenY(Guide.TargetBounds.Bottom));
      DrawOverlayFrameRect(ACanvas, TargetRect, COLOR_SNAP, psDot);
    end;
  end;
  Guides := FGroupDrag.SnapGuides;
  for Guide in Guides do
  begin
    DrawOverlayLine(ACanvas,
      Point(ToScreenX(Guide.StartPoint.X), ToScreenY(Guide.StartPoint.Y)),
      Point(ToScreenX(Guide.EndPoint.X), ToScreenY(Guide.EndPoint.Y)),
      COLOR_SNAP, psDot);
    if Guide.HighlightTarget then
    begin
      TargetRect := Rect(ToScreenX(Guide.TargetBounds.Left),
        ToScreenY(Guide.TargetBounds.Top), ToScreenX(Guide.TargetBounds.Right),
        ToScreenY(Guide.TargetBounds.Bottom));
      DrawOverlayFrameRect(ACanvas, TargetRect, COLOR_SNAP, psDot);
    end;
  end;
  if not FShapeCreation.Active then
    Exit;
  Guides := FShapeCreation.SnapGuides;
  for Guide in Guides do
  begin
    DrawOverlayLine(ACanvas,
      Point(ToScreenX(Guide.StartPoint.X), ToScreenY(Guide.StartPoint.Y)),
      Point(ToScreenX(Guide.EndPoint.X), ToScreenY(Guide.EndPoint.Y)),
      COLOR_SNAP, psDot);
    if Guide.HighlightTarget then
    begin
      TargetRect := Rect(ToScreenX(Guide.TargetBounds.Left),
        ToScreenY(Guide.TargetBounds.Top), ToScreenX(Guide.TargetBounds.Right),
        ToScreenY(Guide.TargetBounds.Bottom));
      DrawOverlayFrameRect(ACanvas, TargetRect, COLOR_SNAP, psDot);
    end;
  end;
end;

{$I ScreenLayoutCanvasTextEditInput.inc}

function TVectArtCanvasControl.HasReferenceBackground: Boolean;
begin
  Result := (FReferenceBackground <> nil) and
    (FReferenceBackground.Width > 0) and
    (FReferenceBackground.Height > 0);
end;

// 文字入力中はPathガイドだけを維持し、入力確定まで変形用の枠とハンドルを隠す。
function TVectArtCanvasControl.EditingTextPath: Boolean;
begin
  Result := FTextEditing and
    (((FEditorState <> nil) and
      (FEditorState.OpenGroupChild is TScreenLayoutTextPathLayer)) or
     ((FDocument <> nil) and (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextPathLayer)));
end;

procedure TVectArtCanvasControl.CalculateCanvasBounds;
var
  AvailableHeight: Integer;
  AvailableWidth: Integer;
  ControlHeight: Integer;
  ControlWidth: Integer;
  DisplayHeight: Integer;
  DisplayWidth: Integer;
  LogicalHeight: Integer;
  LogicalWidth: Integer;
begin
  // Create/Parent/Alignの途中ではまだWinControlのハンドルを作成できない。
  // ClientWidth/ClientHeightは暗黙にHandleNeededを呼ぶため、その期間は
  // ハンドルを必要としないWidth/Heightを使って初期値を計算する。
  if HandleAllocated then
  begin
    ControlWidth := ClientWidth;
    ControlHeight := ClientHeight;
  end
  else
  begin
    ControlWidth := Width;
    ControlHeight := Height;
  end;
  AvailableWidth := Max(ControlWidth - (CANVAS_MARGIN * 2), 1);
  AvailableHeight := Max(ControlHeight - (CANVAS_MARGIN * 2), 1);
  LogicalWidth := DESIGN_CANVAS_WIDTH;
  LogicalHeight := DESIGN_CANVAS_HEIGHT;
  if (FDocument <> nil) and (FDocument.CanvasLayer <> nil) then
  begin
    LogicalWidth := Max(FDocument.CanvasLayer.Width, 1);
    LogicalHeight := Max(FDocument.CanvasLayer.Height, 1);
  end;
  FZoom := Min(AvailableWidth / LogicalWidth,
    AvailableHeight / LogicalHeight);
  FZoom := Min(FZoom, 1.0);
  FZoom := FZoom * FViewZoom;
  DisplayWidth := Max(Round(LogicalWidth * FZoom), 1);
  DisplayHeight := Max(Round(LogicalHeight * FZoom), 1);
  FCanvasBounds := Rect(
    (ControlWidth - DisplayWidth) div 2 + Round(FPanOffset.X),
    (ControlHeight - DisplayHeight) div 2 + Round(FPanOffset.Y),
    (ControlWidth + DisplayWidth) div 2 + Round(FPanOffset.X),
    (ControlHeight + DisplayHeight) div 2 + Round(FPanOffset.Y));
  if FTextEditing then
    UpdateTextEditorBounds;
end;

procedure TVectArtCanvasControl.ConfigureInteraction;
begin
  FInteraction.Configure(FDocument, FCanvasBounds, FZoom);
  if FEditorState = nil then
    FInteraction.SetVertexStructureEditing(False, False)
  else
    FInteraction.SetVertexStructureEditing(
      FEditorState.CurrentTool in [vetLine, vetPath, vetShape, vetTextPath],
      FEditorState.CurrentTool in [vetPath, vetShape]);
end;

procedure TVectArtCanvasControl.SyncSelectedPathVertexMode;
var
  Kind: TScreenLayoutVertexKind;
begin
  if (FEditorState = nil) or
    (FEditorState.CurrentTool <> vetPath) then
    Exit;
  if FInteraction.SelectedPathVertexKind(Kind) then
    FEditorState.NextVertexKind := Kind;
end;

function TVectArtCanvasControl.ApplyPathVertexModeToSelection: Boolean;
begin
  Result := False;
  if (FEditorState = nil) or
    (FEditorState.CurrentTool <> vetPath) then
    Exit;
  ConfigureInteraction;
  Result := FInteraction.SetSelectedPathVertexKind(
    FEditorState.NextVertexKind);
  if Result then
    Invalidate;
end;

function TVectArtCanvasControl.ToScreenX(Value: Single): Integer;
begin
  Result := LogicalToScreenX(Value, FCanvasBounds, FZoom,
    FDocument.CanvasLayer.Width);
end;

function TVectArtCanvasControl.ToScreenY(Value: Single): Integer;
begin
  Result := LogicalToScreenY(Value, FCanvasBounds, FZoom,
    FDocument.CanvasLayer.Height);
end;

function TVectArtCanvasControl.TryClientPointToLogical(
  const ClientPoint: TPoint; out LogicalPoint: TPointF): Boolean;
begin
  CalculateCanvasBounds;
  Result := (FDocument <> nil) and (FDocument.CanvasLayer <> nil) and
    PtInRect(FCanvasBounds, ClientPoint);
  if not Result then
  begin
    LogicalPoint := TPointF.Zero;
    Exit;
  end;
  LogicalPoint := TPointF.Create(ScreenToLogicalX(ClientPoint.X,
    FCanvasBounds, FZoom, FDocument.CanvasLayer.Width),
    ScreenToLogicalY(ClientPoint.Y, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Height));
end;

function TVectArtCanvasControl.DoMouseWheel(Shift: TShiftState;
  WheelDelta: Integer; MousePos: TPoint): Boolean;
var
  CanvasX: Single;
  CanvasY: Single;
  ClientPoint: TPoint;
  NewViewZoom: Single;
begin
  ClientPoint := ScreenToClient(MousePos);
  if not PtInRect(ClientRect, ClientPoint) then
    Exit(inherited DoMouseWheel(Shift, WheelDelta, MousePos));

  Result := True;
  if WheelDelta = 0 then
    Exit;
  CalculateCanvasBounds;
  if FZoom <= 0 then
    Exit;

  // カーソル直下の論理キャンバス座標を、新しい倍率でも同じ位置に保つ。
  CanvasX := (ClientPoint.X - FCanvasBounds.Left) / FZoom;
  CanvasY := (ClientPoint.Y - FCanvasBounds.Top) / FZoom;
  if WheelDelta > 0 then
    NewViewZoom := FViewZoom * VIEW_ZOOM_STEP
  else
    NewViewZoom := FViewZoom / VIEW_ZOOM_STEP;
  NewViewZoom := EnsureRange(NewViewZoom, MIN_VIEW_ZOOM, MAX_VIEW_ZOOM);
  if SameValue(NewViewZoom, FViewZoom) then
    Exit;

  FViewZoom := NewViewZoom;
  FPanOffset := TPointF.Zero;
  CalculateCanvasBounds;
  FPanOffset.X := ClientPoint.X - CanvasX * FZoom - FCanvasBounds.Left;
  FPanOffset.Y := ClientPoint.Y - CanvasY * FZoom - FCanvasBounds.Top;
  CalculateCanvasBounds;
  EndMovePreview;
  FZoomPreviewActive := (FRenderCache.Bitmap.Width > 0) and
    (FRenderCache.Bitmap.Height > 0);
  FZoomRenderTimer.Enabled := False;
  FZoomRenderTimer.Enabled := True;
  Invalidate;
end;

procedure TVectArtCanvasControl.ZoomRenderTimerTick(Sender: TObject);
begin
  FZoomRenderTimer.Enabled := False;
  if not FZoomPreviewActive then
    Exit;
  FZoomPreviewActive := False;
  Invalidate;
end;

procedure TVectArtCanvasControl.EndPan;
begin
  if not FPanning then
    Exit;
  FPanning := False;
  MouseCapture := False;
  Cursor := crDefault;
end;

procedure TVectArtCanvasControl.CMMouseLeave(var Message: TMessage);
begin
  inherited;
  if not FPointerInside then
    Exit;
  FPointerInside := False;
  Invalidate;
end;

function TVectArtCanvasControl.StrokeWidthCursorVisible: Boolean;
begin
  Result := FPointerInside and (FEditorState <> nil) and
    (FEditorState.CurrentTool = vetFreehand) and
    PtInRect(FCanvasBounds, FPointerPosition) and not FPanning and
    not FTextEditing;
end;

function TVectArtCanvasControl.StrokeWidthCursorDiameter: Single;
begin
  Result := FEditorState.LineStrokeWidth * FZoom;
  if FPenPointerActive and FPenPressureAvailable and FShapeCreation.Active then
    Result := Result * FPenPressure;
end;

procedure TVectArtCanvasControl.UpdatePenPressure(MessageId: Cardinal;
  WParam: WPARAM);
var
  PenInfo: POINTER_PEN_INFO;
  PointerId: UINT32;
  PointerType: POINTER_INPUT_TYPE;
begin
  PointerId := GET_POINTERID_WPARAM(WParam);
  if not GetPointerType(PointerId, @PointerType) or
    (PointerType <> DWORD(Ord(PT_PEN))) then
  begin
    if MessageId = WM_POINTERDOWN then
    begin
      FPenPointerActive := False;
      FPenPressureAvailable := False;
    end;
    Exit;
  end;
  PenInfo := Default(POINTER_PEN_INFO);
  if not GetPointerPenInfo(PointerId, @PenInfo) then
    Exit;
  if (MessageId = WM_POINTERDOWN) or
    ((PenInfo.pointerInfo.pointerFlags and POINTER_FLAG_INCONTACT) <> 0) then
    FPenPointerActive := True;
  FPenPressureAvailable := (PenInfo.penMask and PEN_MASK_PRESSURE) <> 0;
  if FPenPressureAvailable then
    FPenPressure := EnsureRange(PenInfo.pressure / 1024.0, 0.0, 1.0);
  if FPenPointerActive then
    Invalidate;
end;

procedure TVectArtCanvasControl.KeyDown(var Key: Word;
  Shift: TShiftState);
begin
  if (Key = VK_ESCAPE) and FTransformInteraction.Finish(True) then
  begin
    EndMovePreview;
    Key := 0;
    MouseCapture := False;
    Invalidate;
    Exit;
  end;
  if (Key = VK_ESCAPE) and FInteraction.CancelTextSpacingDrag then
  begin
    Key := 0;
    MouseCapture := False;
    Invalidate;
    Exit;
  end;
  inherited KeyDown(Key, Shift);
end;

function TVectArtCanvasControl.TransformDragging: Boolean;
begin
  Result := FTransformInteraction.Active;
end;

procedure TVectArtCanvasControl.CancelTransformDrag;
begin
  FTransformInteraction.Finish(True);
  EndMovePreview;
  MouseCapture := False;
  Cursor := crDefault;
  Invalidate;
end;

function TVectArtCanvasControl.GetEditHistory: TVectArtEditHistory;
begin
  Result := FInteraction.EditHistory;
end;

{$I ScreenLayoutCanvasMouse.inc}

procedure TVectArtCanvasControl.Paint;
begin
  CalculateCanvasBounds;
  ConfigureInteraction;
  FShapeCreation.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  UpdateRenderedDocument;
  FPlacementPreview.Update(FDocument, FEditorState, FShapeCreation.PreviewRect, FCanvasBounds, FZoom);
  if FDirect2DEnabled then
    try
      PaintDirect2D;
      Exit;
    except
      FDirect2DEnabled := False;
    end;
  PaintGDI;
end;

procedure TVectArtCanvasControl.UpdateRenderedDocument;
var
  Height: Integer;
  InputTextLayer: TScreenLayoutTextLayer;
  PreviewStrokeWidth: Single;
  Width: Integer;
begin
  if (FDocument = nil) or (FDocument.CanvasLayer = nil) then
  begin
    FRenderCache.Reset;
    Exit;
  end;
  // The editor only needs as many pixels as are currently visible. Keeping
  // the native document size while zoomed out makes interactive blur and
  // shadow changes needlessly process millions of hidden pixels.
  Width := Max(Min(FCanvasBounds.Width,
    FDocument.CanvasLayer.Width), 1);
  Height := Max(Min(FCanvasBounds.Height,
    FDocument.CanvasLayer.Height), 1);
  PreviewStrokeWidth := 0.0;
  if ENABLE_THIN_STROKE_PREVIEW and (FZoom > 0) then
    PreviewStrokeWidth := MIN_PREVIEW_STROKE_WIDTH_PIXELS / FZoom;
  InputTextLayer := nil;
  if FTextEditing then
    InputTextLayer := EditingTextLayer;
  FRenderCache.Update(FDocument, Width, Height, PreviewStrokeWidth,
    InputTextLayer, FTextInputOutlineColor, FZoomPreviewActive,
    FInteraction.Moving or FTransformInteraction.Moving);
end;

{$I ScreenLayoutCanvasDirect2D.inc}

{$I ScreenLayoutCanvasGDI.inc}

procedure TVectArtCanvasControl.SetReferenceBackgroundRgba(
  const Pixels: TBytes; Width, Height: Integer);
var
  Destination: PByte;
  Source: PByte;
  X: Integer;
  Y: Integer;
  Token: TGUID;
begin
  CreateGUID(Token);
  FReferenceBackgroundToken := GUIDToString(Token);
  FReferenceBackground.SetSize(0, 0);
  if (Width <= 0) or (Height <= 0) or
    (Length(Pixels) <> NativeInt(Width) * Height * 4) then
  begin
    Invalidate;
    Exit;
  end;
  FReferenceBackground.PixelFormat := pf32bit;
  FReferenceBackground.SetSize(Width, Height);
  FReferenceBackground.AlphaFormat := afIgnored;
  Source := @Pixels[0];
  for Y := 0 to Height - 1 do
  begin
    Destination := FReferenceBackground.ScanLine[Y];
    for X := 0 to Width - 1 do
    begin
      Destination[0] := Source[2];
      Destination[1] := Source[1];
      Destination[2] := Source[0];
      Destination[3] := 255;
      Inc(Destination, 4);
      Inc(Source, 4);
    end;
  end;
  Invalidate;
end;

procedure TVectArtCanvasControl.CopyReferenceBackground(Target: TBitmap);
begin
  Target.Assign(FReferenceBackground);
end;

procedure TVectArtCanvasControl.Resize;
begin
  inherited Resize;
  CalculateCanvasBounds;
  Invalidate;
end;

procedure TVectArtCanvasControl.SetDocument(const Value: TVectArtDocument);
begin
  if FDocument = Value then
    Exit;
  if FTextEditing then
    FinishTextEdit(True, False);
  EndMovePreview;
  FZoomRenderTimer.Enabled := False;
  FZoomPreviewActive := False;
  FDocument := Value;
  FRenderCache.Reset;
  FPanOffset := TPointF.Zero;
  FViewZoom := 1.0;
  CalculateCanvasBounds;
  Invalidate;
end;

procedure TVectArtCanvasControl.SetEditHistory(
  const Value: TVectArtEditHistory);
begin
  FInteraction.EditHistory := Value;
end;

procedure TVectArtCanvasControl.SetEditorState(
  const Value: TVectArtEditorState);
begin
  FEditorState := Value;
  Invalidate;
end;

procedure TVectArtCanvasControl.WndProc(var Message: TMessage);
begin
  if (Message.Msg = WM_POINTERDOWN) or
    (Message.Msg = WM_POINTERUPDATE) or (Message.Msg = WM_POINTERUP) then
    UpdatePenPressure(Message.Msg, Message.WParam);
  inherited WndProc(Message);
end;

end.

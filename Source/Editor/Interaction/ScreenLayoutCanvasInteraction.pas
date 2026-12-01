// 編集キャンバス上の選択、範囲選択、共通変形と各編集操作への入力振り分けを管理する。
unit ScreenLayoutCanvasInteraction;

interface

uses
  System.Classes, System.Generics.Collections, System.Types, Vcl.Controls,
  ScreenLayoutDocument, ScreenLayoutEditHistory, ScreenLayoutProjectiveTransform,
  ScreenLayoutEditCommands,
  ScreenLayoutPathInteraction, ScreenLayoutSelectionGeometry,
  ScreenLayoutShapeInteraction, ScreenLayoutSnapGeometry,
  ScreenLayoutTextPathCharacterInteraction;

type
  TVectArtCanvasDragMode = (vcdmNone, vcdmMove, vcdmResize, vcdmRotate,
    vcdmRangeSelect, vcdmRoundedRadius, vcdmRoundedCornerRadius,
    vcdmArcStartAngle, vcdmArcEndAngle,
    vcdmTextLetterSpacing, vcdmTextLineSpacing,
    vcdmTextIndividualLetterSpacing,
    vcdmTextPathCharacterMove, vcdmTextPathCharacterResize,
    vcdmPathVertex, vcdmPathBezierHandle, vcdmPathWidth,
    vcdmShapeVertex,
    vcdmShapeBezierHandle);

  TScreenLayoutTextSpacingHandles = record
    LetterLineStart: TPoint; // 字間の左右矢印を構成する軸の始点。
    LetterLineEnd: TPoint;   // 字間の左右矢印を構成する軸の終点。
    LetterHandle: TRect;     // 字間矢印の画面座標上の当たり判定範囲。
    LineLineStart: TPoint;   // 行間の上下矢印を構成する軸の始点。
    LineLineEnd: TPoint;     // 行間の上下矢印を構成する軸の終点。
    LineHandle: TRect;       // 行間矢印の画面座標上の当たり判定範囲。
    HasLineSpacing: Boolean; // 複数行で行間操作を表示する場合にTrue。
  end;

  TScreenLayoutTextIndividualSpacingHandle = record
    GapIndex: Integer; // 先頭から何番目の文字境界か。
    LineStart: TPoint; // 既存の左右矢印描画へ渡す軸の始点。
    LineEnd: TPoint;   // 既存の左右矢印描画へ渡す軸の終点。
    HitRect: TRect;    // 近接する境界を区別する当たり判定範囲。
  end;

  TScreenLayoutArcAngleHandles = record
    StartHandle: TRect; // 開始角を変更する画面座標上のハンドル。
    EndHandle: TRect;   // 終了角を変更する画面座標上のハンドル。
  end;

  TScreenLayoutRoundedCorner = (slrcNone, slrcTopLeft, slrcTopRight,
    slrcBottomRight, slrcBottomLeft);

  TScreenLayoutRoundedCornerHandle = record
    Bounds: TRect;                       // 画面座標での表示・当たり判定範囲。
    Corner: TScreenLayoutRoundedCorner; // このハンドルが調整する隅。
    Selected: Boolean;                  // 個別調整の対象として選択中ならTrue。
  end;

  TScreenLayoutBezierHandleKind =
    ScreenLayoutShapeInteraction.TScreenLayoutBezierHandleKind;
  TScreenLayoutBezierHandles =
    ScreenLayoutShapeInteraction.TScreenLayoutBezierHandles;
  TScreenLayoutVertexKindButton =
    ScreenLayoutShapeInteraction.TScreenLayoutVertexKindButton;
  TScreenLayoutPathWidthHandle =
    ScreenLayoutPathInteraction.TScreenLayoutPathWidthHandle;

  TVectArtCanvasInteraction = class
  private
    FCanvasBounds: TRect;
    FDocument: TVectArtDocument;
    FEditHistory: TVectArtEditHistory;
    FDragHandle: TVectArtSelectionHandle;
    FDragLayerIndex: Integer;
    FDragIsImage: Boolean;
    FDragIsGroup: Boolean;
    FDragIsPath: Boolean;
    FDragIsShape: Boolean; // 単一Shapeの輪郭を直接変形している状態。
    FDragIsText: Boolean;  // 単一Textの変形モードを伴う枠操作中ならTrue。
    FDragIsTextPath: Boolean; // 文字パス専用の選択枠を操作している状態。
    FDragMode: TVectArtCanvasDragMode;
    FMoveLayerIndices: TArray<Integer>;
    FMoveStartBounds: TArray<TRectF>;
    FMoveGroupLayerIndices: TArray<Integer>;
    FMoveGroupDX: Single;
    FMoveGroupDY: Single;
    FMoveImageLayerIndices: TArray<Integer>;
    FMoveStartImagePoints: TArray<TVectArtImagePoints>;
    FMovePathLayerIndices: TArray<Integer>;
    FMoveStartPathVertices: TArray<TArray<TScreenLayoutVertex>>;
    FMoveShapeLayerIndices: TArray<Integer>; // 複数選択中のShapeレイヤー番号。
    FMoveStartShapeContours: TArray<TArray<TScreenLayoutContour>>; // ドラッグ開始時の輪郭群。
    FDragStartBounds: TRectF;
    FDragCurrentGroupBounds: TRectF;
    FGroupRotationCenter: TPointF;
    FGroupRotationDegrees: Single;
    FArcStartAngle: Single;
    FArcStartSweep: Single;
    FDragStartImagePoints: TVectArtImagePoints;
    FDragStartPathVertices: TArray<TScreenLayoutVertex>;
    FDragStartShapeContours: TArray<TScreenLayoutContour>; // 単一Shapeの変更前輪郭。
    FTextSpacingStartData: TArray<TScreenLayoutTextData>;
    FTextSpacingLayerIndices: TArray<Integer>;
    FTextSpacingCenter: TPointF;
    FTextSpacingRotation: Single;
    FTextSpacingFontSize: Single;
    FTextSpacingGapIndex: Integer;
    FTextResizeStartData: TScreenLayoutTextData;
    FTextPathCharacterClickCandidate: Integer;
    FTextPathCharacterInteraction:
      TScreenLayoutTextPathCharacterInteraction;
    FPathInteraction: TScreenLayoutPathInteraction;
    FPathStructureEditingEnabled: Boolean;
    FShapeInteraction: TScreenLayoutShapeInteraction;
    FShapeStructureEditingEnabled: Boolean;
    FSnapGuides: TArray<TScreenLayoutSnapGuide>;
    FDragStartMouse: TPoint;
    FAxisAlignedSelection: Boolean;
    FMoveOccurred: Boolean;
    FDeferredMoveNotification: Boolean; // 移動中の外部UI通知を確定時までまとめる。
    FRotationSnapped: Boolean;
    FRotationStartMouseAngle: Single;
    FRotationStartValue: Single;
    FRoundedRadiusStartValue: TScreenLayoutCornerRadii;
    FSelectedRoundedCorner: TScreenLayoutRoundedCorner;
    FRangeCurrent: TPoint;
    FRangeStart: TPoint;
    FSelectionModeLayerIndex: Integer;
    FToggleSelectionModeOnClick: Boolean;
    FClickTopLayerIndex: Integer;
    FSelectBehindOnClick: Boolean;
    FZoom: Single;
    function MapSelectedScreenPoint(const Point: TPoint; ToSource: Boolean = False): TPoint;
    function MapSelectedScreenRect(const Bounds: TRect): TRect;
    procedure EndDrag;
    procedure AdjustResizeSnapPoint(Shift: TShiftState; var X, Y: Integer);
    procedure AdjustVertexSnapPoint(Shift: TShiftState; var X, Y: Integer);
    procedure ApplyRangeSelection;
    procedure ApplyResizeSelection(Shift: TShiftState; X, Y: Integer);
    procedure ApplyImageResize(X, Y: Integer);
    procedure CaptureMoveSelection;
    procedure CommitBoundsCommand;
    procedure CommitArcAnglesCommand;
    procedure CommitRotationCommand;
    procedure CommitRoundedRadiusCommand;
    procedure CommitImagePointsCommand;
    procedure CommitPathVerticesCommand;
    procedure CommitShapeContoursCommand;
    procedure CommitTextSpacingCommand;
    procedure CommitTextPathRotationCommand;
    procedure CommitTextResizeCommand;
    function ResetSelectedRotation: Boolean;
    function AxisAlignedResizedBounds(X, Y: Integer;
      RotationDegrees: Single): TRectF;
    function GetDragging: Boolean;
    function GetMoving: Boolean;
    function GetRangeSelecting: Boolean;
    function GetRangeSelectionRect: TRect;
    procedure SetEditHistory(Value: TVectArtEditHistory);
    function HitTestLayer(X, Y: Integer; StartIndex: Integer = -1;
      SelectedOnly: Boolean = False): Integer;
    function NextLayerBehindAt(X, Y, CurrentIndex: Integer): Integer;
    function LayerScreenRect(Index: Integer): TRect;
    function ResizedBounds(X, Y: Integer): TRectF;
    function UniformResizedBounds(X, Y: Integer): TRectF;
    function SelectionContainsLockedLayer: Boolean;
    function SelectedLayersFrameOffset: Integer;
    function SelectedLayerSelectionGeometry(
      out Geometry: TVectArtSelectionGeometry): Boolean;
    function SelectedLayersLogicalRect: TRectF;
    function SelectedLayersScreenRect: TRect;
    function SelectedArcAngleHandlesCore(
      out Handles: TScreenLayoutArcAngleHandles): Boolean;
    function SelectedRoundedRectangleCornerHandles:
      TArray<TScreenLayoutRoundedCornerHandle>;
    function SelectedRoundedRectangleRadiusHandle(
      out HandleRect: TRect): Boolean;
    function SelectedTextSpacingHandlesCore(
      out Handles: TScreenLayoutTextSpacingHandles): Boolean;
    function SelectedTextIndividualSpacingHandlesCore:
      TArray<TScreenLayoutTextIndividualSpacingHandle>;
    function ToLogicalX(Value: Single): Single;
    function ToLogicalY(Value: Single): Single;
    function ToScreenX(Value: Single): Integer;
    function ToScreenY(Value: Single): Integer;
  public
    constructor Create;
    destructor Destroy; override;
    // 操作対象と論理座標変換に必要な現在のキャンバス状態を設定する。
    procedure Configure(ADocument: TVectArtDocument;
      const ACanvasBounds: TRect; AZoom: Single);
    // 現在位置で開始できる編集操作に対応したカーソルを返す。
    function CursorAt(X, Y: Integer): TCursor;
    // 拡張当たり判定内のベジェ制御点を返す。
    function BezierHandleAt(X, Y: Integer): TScreenLayoutBezierHandleKind;
    // 画面座標の最前面にある表示レイヤーを返し、該当しなければ-1を返す。
    function LayerAt(X, Y: Integer): Integer;
    // 画面座標に重なる表示レイヤーを前面から背面の順で返す。
    function LayersAt(X, Y: Integer): TArray<Integer>;
    // 修飾キーなしの押下を処理し、マウスキャプチャが必要ならTrueを返す。
    function MouseDown(Button: TMouseButton; X, Y: Integer): Boolean;
      overload;
    // 選択変更またはドラッグを開始し、マウスキャプチャが必要ならTrueを返す。
    function MouseDown(Button: TMouseButton; Shift: TShiftState;
      X, Y: Integer): Boolean; overload;
    // 現在ツールで許可した選択頂点編集だけを処理し、操作した場合にTrueを返す。
    function MouseDownSelectedVertex(Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer;
      out CaptureNeeded: Boolean): Boolean;
    // 進行中のドラッグをDocumentへ反映し、再描画が必要ならTrueを返す。
    function MouseMove(Shift: TShiftState; X, Y: Integer): Boolean;
    // ドラッグ結果をUndo履歴へ確定し、操作を終了した場合にTrueを返す。
    function MouseUp(Button: TMouseButton): Boolean;
    // 進行中の字間・行間ドラッグを開始前の状態へ戻す。
    function CancelTextSpacingDrag: Boolean;
    // 単一選択されたPathのアンカーを画面座標の矩形列として返す。
    function SelectedPathVertexRects: TArray<TRect>;
    // 単一選択されたPathの直線・ベジェを表示用の画面座標点列として返す。
    function SelectedPathPoints: TArray<TPoint>;
    // 単一選択された可変幅Pathの中心と左右幅ハンドルを返す。
    function SelectedPathWidthHandles:
      TArray<TScreenLayoutPathWidthHandle>;
    // パス編集で選択中のアンカー種別を返す。
    function SelectedPathVertexKind(
      out Kind: TScreenLayoutVertexKind): Boolean;
    // パス編集で選択中のアンカーへ種別を適用する。
    function SetSelectedPathVertexKind(
      Kind: TScreenLayoutVertexKind): Boolean;
    // 単一選択されたShapeの全輪郭アンカーを画面座標の矩形列として返す。
    function SelectedShapeVertexRects: TArray<TRect>;
    // 選択頂点の外側へ表示する鋭角／ベジェ種別ボタンを返す。
    function SelectedShapeVertexKindButtons:
      TArray<TScreenLayoutVertexKindButton>;
    // 種別編集対象として選択されたPath／Shapeアンカーの画面座標を返す。
    function SelectedShapeVertexRect(out VertexRect: TRect): Boolean;
    // 選択中のベジェ頂点について、接線と両側の制御ハンドルを返す。
    function SelectedShapeBezierHandles(
      out Handles: TScreenLayoutBezierHandles): Boolean;
    // 単一選択中の楕円弧について、開始角と終了角の編集ハンドルを返す。
    function SelectedArcAngleHandles(
      out Handles: TScreenLayoutArcAngleHandles): Boolean;
    // 選択Textの字間・行間を直接編集する寸法線とハンドルを返す。
    function SelectedTextSpacingHandles(
      out Handles: TScreenLayoutTextSpacingHandles): Boolean;
    // 1行Textの各文字境界へ表示する個別字間調整矢印を返す。
    function SelectedTextIndividualSpacingHandles:
      TArray<TScreenLayoutTextIndividualSpacingHandle>;
    // 個別サイズ編集で選択した文字セルの回転済み選択枠を返す。
    function SelectedTextPathCharacterGeometry(
      out Geometry: TVectArtSelectionGeometry): Boolean;
    // 字間・行間ドラッグ中の種別と現在比率を、数値プレビュー表示用に返す。
    function TextSpacingDragValue(out IsLetterSpacing: Boolean;
      out Ratio: Single): Boolean;
    function IndividualTextSpacingDragValue(out GapIndex: Integer;
      out Ratio: Single): Boolean;
    // 単一選択中の角丸四角について、4隅共通の半径ハンドルを返す。
    function RoundedRectangleRadiusHandle(out HandleRect: TRect): Boolean;
    // 4隅の個別半径を選択・調整するハンドルを返す。
    function RoundedRectangleCornerHandles:
      TArray<TScreenLayoutRoundedCornerHandle>;
    // 対応する作成ツールの選択中だけ、頂点の追加・削除・移動・種別変更を許可する。
    procedure SetVertexStructureEditing(PathEnabled, ShapeEnabled: Boolean);
    // 回転角を独立して保持し、形状を変えずに0度へ戻せる単一選択かを返す。
    function CanResetSelectedRotation: Boolean;
    property Dragging: Boolean read GetDragging;
    // 通常のオブジェクト移動ドラッグ中だけTrue。
    property Moving: Boolean read GetMoving;
    property AxisAlignedSelection: Boolean read FAxisAlignedSelection;
    property EditHistory: TVectArtEditHistory read FEditHistory
      write SetEditHistory;
    property RangeSelecting: Boolean read GetRangeSelecting;
    property RangeSelectionRect: TRect read GetRangeSelectionRect;
    // 回転操作が主要角度またはShift刻みに吸着している間だけTrue。
    property RotationSnapped: Boolean read FRotationSnapped;
    // 移動中に一致した対象と座標をキャンバスへ表示する論理ガイド線。
    property SnapGuides: TArray<TScreenLayoutSnapGuide> read FSnapGuides;
  end;

implementation

uses
  System.Math, System.Skia, ScreenLayoutEllipseGeometry,
  ScreenLayoutGeometry, ScreenLayoutGroupCommands,
  ScreenLayoutGroupTransformCommands,
  ScreenLayoutInteractionGeometry, ScreenLayoutLayerGeometry,
  ScreenLayoutShapeEditCommands, ScreenLayoutPathOperations,
  ScreenLayoutShapeOperations, ScreenLayoutShapePath,
  ScreenLayoutTextCommands, ScreenLayoutTextGeometry,
  ScreenLayoutTextPathGeometry;

function SelectionHasDisplayTransform(Document: TVectArtDocument): Boolean;
var
  I: Integer;
begin
  Result := False;
  if Document = nil then
    Exit;
  for I := 1 to Document.LayerCount - 1 do
    if Document.IsLayerSelected(I) and
      not Document[I].Transform.IsIdentity then
      Exit(True);
end;

function NormalizeScreenLayoutRotationDelta(Value: Single): Single;
begin
  Result := Value;
  while Result > 180 do
    Result := Result - 360;
  while Result < -180 do
    Result := Result + 360;
end;

function ScreenLayoutRotationDragDelta(CurrentAngle, StartAngle,
  StartRotation: Single; Shift: TShiftState; out Snapped: Boolean): Single;
const
  SHIFT_ANGLE_INTERVAL = 15.0;
var
  ProposedRotation: Single;
  SnappedRotation: Single;
begin
  Snapped := False;
  Result := NormalizeScreenLayoutRotationDelta(CurrentAngle - StartAngle);
  if ssShift in Shift then
  begin
    Result := Round(Result / SHIFT_ANGLE_INTERVAL) * SHIFT_ANGLE_INTERVAL;
    Snapped := True;
  end
  else if not (ssAlt in Shift) then
  begin
    ProposedRotation := StartRotation + Result;
    if SnapScreenLayoutAngle(ProposedRotation, SnappedRotation) then
    begin
      Result := NormalizeScreenLayoutRotationDelta(
        Result + SnappedRotation - ProposedRotation);
      Snapped := True;
    end;
  end;
end;

const
  MIN_RECTANGLE_SIZE = 16.0;
  MOVE_DRAG_THRESHOLD = 6;
  ROUNDED_RADIUS_HANDLE_SIZE = 10;
  ROUNDED_RADIUS_HANDLE_MIN_OFFSET = 12;
  ROUNDED_CORNER_HANDLE_SIZE = 8;
  ROUNDED_CORNER_HANDLE_MIN_OFFSET = 22;
  ARC_ANGLE_HANDLE_SIZE = 12;
  TEXT_SPACING_ARROW_HALF_LENGTH = 20;
  TEXT_SPACING_ARROW_OUTSIDE_OFFSET = 24;
  TEXT_SPACING_HIT_ALONG_HALF_LENGTH = 23;
  TEXT_SPACING_HIT_CROSS_HALF_LENGTH = 10;

function RoundedCornerCursor(
  Corner: TScreenLayoutRoundedCorner): TCursor;
begin
  if Corner in [slrcTopRight, slrcBottomLeft] then
    Result := crSizeNESW
  else
    Result := crSizeNWSE;
end;


constructor TVectArtCanvasInteraction.Create;
begin
  inherited Create;
  FPathInteraction := TScreenLayoutPathInteraction.Create;
  FShapeInteraction := TScreenLayoutShapeInteraction.Create;
  FTextPathCharacterInteraction :=
    TScreenLayoutTextPathCharacterInteraction.Create;
  FDragLayerIndex := -1;
  FTextPathCharacterClickCandidate := -1;
  FTextSpacingGapIndex := -1;
  FSelectionModeLayerIndex := -1;
  FClickTopLayerIndex := -1;
end;

destructor TVectArtCanvasInteraction.Destroy;
begin
  if FDeferredMoveNotification and (FDocument <> nil) then
    FDocument.EndDeferredNotification;
  FTextPathCharacterInteraction.Free;
  FPathInteraction.Free;
  FShapeInteraction.Free;
  inherited Destroy;
end;

procedure TVectArtCanvasInteraction.Configure(ADocument: TVectArtDocument;
  const ACanvasBounds: TRect; AZoom: Single);
var
  SelectedLayerIndex: Integer;
begin
  SelectedLayerIndex := -1;
  if (ADocument <> nil) and (ADocument.SelectionCount = 1) then
    SelectedLayerIndex := ADocument.SelectedIndex;
  if (ADocument <> FDocument) or
    (SelectedLayerIndex <> FSelectionModeLayerIndex) then
  begin
    FAxisAlignedSelection := False;
    FSelectedRoundedCorner := slrcNone;
    FSelectionModeLayerIndex := SelectedLayerIndex;
  end;
  FDocument := ADocument;
  FCanvasBounds := ACanvasBounds;
  FZoom := AZoom;
  FPathInteraction.Configure(ADocument, FEditHistory, ACanvasBounds, AZoom);
  FShapeInteraction.Configure(ADocument, FEditHistory, ACanvasBounds, AZoom);
  FTextPathCharacterInteraction.Configure(ADocument, FEditHistory,
    ACanvasBounds, AZoom);
end;

procedure TVectArtCanvasInteraction.SetEditHistory(Value: TVectArtEditHistory);
begin
  FEditHistory := Value;
  FPathInteraction.Configure(FDocument, Value, FCanvasBounds, FZoom);
  FShapeInteraction.Configure(FDocument, Value, FCanvasBounds, FZoom);
  FTextPathCharacterInteraction.Configure(FDocument, Value,
    FCanvasBounds, FZoom);
end;

function TVectArtCanvasInteraction.ToLogicalX(Value: Single): Single;
begin
  Result := ScreenToLogicalX(Value, FCanvasBounds, FZoom,
    FDocument.CanvasLayer.Width);
end;

function TVectArtCanvasInteraction.ToLogicalY(Value: Single): Single;
begin
  Result := ScreenToLogicalY(Value, FCanvasBounds, FZoom,
    FDocument.CanvasLayer.Height);
end;

function TVectArtCanvasInteraction.ToScreenX(Value: Single): Integer;
begin
  Result := LogicalToScreenX(Value, FCanvasBounds, FZoom,
    FDocument.CanvasLayer.Width);
end;

function TVectArtCanvasInteraction.ToScreenY(Value: Single): Integer;
begin
  Result := LogicalToScreenY(Value, FCanvasBounds, FZoom,
    FDocument.CanvasLayer.Height);
end;

{$I ScreenLayoutCanvasInteractionHandles.inc}

function TVectArtCanvasInteraction.CursorAt(X, Y: Integer): TCursor;
var
  ArcHandles: TScreenLayoutArcAngleHandles;
  CornerHandle: TScreenLayoutRoundedCornerHandle;
  CornerHandles: TArray<TScreenLayoutRoundedCornerHandle>;
  Geometry: TVectArtSelectionGeometry;
  Handle: TVectArtSelectionHandle;
  LayerIndex: Integer;
  SelectionRect: TRect;
  TextIndividualHandle: TScreenLayoutTextIndividualSpacingHandle;
  TextIndividualHandles: TArray<TScreenLayoutTextIndividualSpacingHandle>;
  TextSpacingHandles: TScreenLayoutTextSpacingHandles;
  VertexRect: TRect;
  VertexCursor: TCursor;
begin
  Result := crDefault;
  if FDragMode = vcdmMove then
    Exit(crSizeAll);
  if FDragMode = vcdmResize then
    Exit(SelectionHandleCursor(FDragHandle));
  if FDragMode = vcdmRotate then
    Exit(RotationHandleCursor);
  if FDragMode = vcdmRoundedRadius then
    Exit(crSizeWE);
  if FDragMode = vcdmRoundedCornerRadius then
    Exit(RoundedCornerCursor(FSelectedRoundedCorner));
  if FDragMode in [vcdmArcStartAngle, vcdmArcEndAngle] then
    Exit(crCross);
  if FDragMode in [vcdmTextLetterSpacing,
    vcdmTextIndividualLetterSpacing] then
    Exit(crSizeWE);
  if FDragMode = vcdmTextLineSpacing then
    Exit(crSizeNS);
  if FDragMode in [vcdmTextPathCharacterMove,
    vcdmTextPathCharacterResize] then
  begin
    if FTextPathCharacterInteraction.CursorAt(X, Y, VertexCursor) then
      Exit(VertexCursor);
    Exit(crSizeAll);
  end;
  if FDragMode = vcdmRangeSelect then
    Exit(crCross);
  if FDragMode in [vcdmPathVertex, vcdmPathBezierHandle, vcdmShapeVertex,
    vcdmShapeBezierHandle] then
    Exit(crSizeAll);
  if FDragMode = vcdmPathWidth then
    Exit(crSizeAll);
  if FDocument = nil then
    Exit;
  if FPathInteraction.WidthCursorAt(
    MapSelectedScreenPoint(Point(X, Y), True).X,
    MapSelectedScreenPoint(Point(X, Y), True).Y, VertexCursor) then
    Exit(VertexCursor);
  if FPathStructureEditingEnabled then
  begin
    if FPathInteraction.CursorAt(MapSelectedScreenPoint(Point(X,Y),True).X,
      MapSelectedScreenPoint(Point(X,Y),True).Y, VertexCursor) then
      Exit(VertexCursor);
  end
  else
    for VertexRect in SelectedPathVertexRects do
      if PtInRect(VertexRect, Point(X, Y)) then
        Exit(crCross);
  if FShapeStructureEditingEnabled then
  begin
    if FShapeInteraction.CursorAt(MapSelectedScreenPoint(Point(X,Y),True).X,
      MapSelectedScreenPoint(Point(X,Y),True).Y, VertexCursor) then
      Exit(VertexCursor);
  end
  else
    for VertexRect in SelectedShapeVertexRects do
      if PtInRect(VertexRect, Point(X, Y)) then
        Exit(crCross);
  if SelectedArcAngleHandlesCore(ArcHandles) and
    not FDocument[FDocument.SelectedIndex].Locked and
    (PtInRect(ArcHandles.StartHandle, Point(X, Y)) or
     PtInRect(ArcHandles.EndHandle, Point(X, Y))) then
    Exit(crCross);
  if SelectedTextSpacingHandlesCore(TextSpacingHandles) then
  begin
    if PointHitsTextSpacingArrow(Point(X, Y),
      TextSpacingHandles.LetterLineStart,
      TextSpacingHandles.LetterLineEnd) then
      Exit(crSizeWE);
    if TextSpacingHandles.HasLineSpacing and
      PointHitsTextSpacingArrow(Point(X, Y),
        TextSpacingHandles.LineLineStart,
        TextSpacingHandles.LineLineEnd) then
      Exit(crSizeNS);
  end;
  TextIndividualHandles := SelectedTextIndividualSpacingHandlesCore;
  for TextIndividualHandle in TextIndividualHandles do
    if PtInRect(TextIndividualHandle.HitRect, Point(X, Y)) then
      Exit(crSizeWE);
  if SelectedRoundedRectangleRadiusHandle(SelectionRect) and
    not FDocument[FDocument.SelectedIndex].Locked and
    PtInRect(SelectionRect, Point(X, Y)) then
    Exit(crSizeWE);
  CornerHandles := SelectedRoundedRectangleCornerHandles;
  for CornerHandle in CornerHandles do
    if not FDocument[FDocument.SelectedIndex].Locked and
      PtInRect(CornerHandle.Bounds, Point(X, Y)) then
      Exit(RoundedCornerCursor(CornerHandle.Corner));
  if FTextPathCharacterInteraction.CursorAt(X, Y, VertexCursor) then
    Exit(VertexCursor);
  SelectionRect := SelectedLayersScreenRect;
  if not SelectionRect.IsEmpty and not SelectionContainsLockedLayer then
  begin
    if not SelectedLayerSelectionGeometry(Geometry) then
      Geometry := BuildSelectionGeometry(SelectionRect,
        SelectedLayersFrameOffset);
    if not FAxisAlignedSelection and (FDocument.SelectionCount = 1) and
      ((FDocument[FDocument.SelectedIndex] is TScreenLayoutGroupLayer) or
       (FDocument[FDocument.SelectedIndex] is TScreenLayoutRectangleLineLayer) or
       (FDocument[FDocument.SelectedIndex] is TVectArtRectangleLayer) or
       (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) or
       (FDocument[FDocument.SelectedIndex] is TVectArtImageLayer) or
       (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) or
       (FDocument[FDocument.SelectedIndex] is TScreenLayoutShapeLayer)) and
      HitTestRotationHandle(Point(X, Y), Geometry) then
      Exit(RotationHandleCursor);
    Handle := HitTestSelectionHandle(Point(X, Y), Geometry);
    if Handle <> vshNone then
      Exit(SelectionHandleCursor(Handle));
  end;
  LayerIndex := HitTestLayer(X, Y);
  if (LayerIndex >= 0) and not FDocument[LayerIndex].Locked and
    not SelectionContainsLockedLayer then
    Result := crSizeAll;
end;

function TVectArtCanvasInteraction.BezierHandleAt(X,
  Y: Integer): TScreenLayoutBezierHandleKind;
var
  Handles: TScreenLayoutBezierHandles;
begin
  Result := slbhNone;
  if (FDocument = nil) or SelectionContainsLockedLayer or
    not SelectedShapeBezierHandles(Handles) then
    Exit;
  Result := ScreenLayoutBezierHandleAt(Handles, Point(X, Y));
end;

{$I ScreenLayoutCanvasInteractionDrag.inc}

function TVectArtCanvasInteraction.GetDragging: Boolean;
begin
  Result := FDragMode <> vcdmNone;
end;

function TVectArtCanvasInteraction.GetMoving: Boolean;
begin
  Result := FDragMode = vcdmMove;
end;

function TVectArtCanvasInteraction.GetRangeSelectionRect: TRect;
begin
  Result := Rect(Min(FRangeStart.X, FRangeCurrent.X),
    Min(FRangeStart.Y, FRangeCurrent.Y),
    Max(FRangeStart.X, FRangeCurrent.X),
    Max(FRangeStart.Y, FRangeCurrent.Y));
end;

function TVectArtCanvasInteraction.GetRangeSelecting: Boolean;
begin
  Result := FDragMode = vcdmRangeSelect;
end;

{$I ScreenLayoutCanvasInteractionSelection.inc}

{$I ScreenLayoutCanvasInteractionMouse.inc}

function TVectArtCanvasInteraction.CancelTextSpacingDrag: Boolean;
var
  I: Integer;
begin
  Result := FDragMode in [vcdmTextLetterSpacing,
    vcdmTextLineSpacing, vcdmTextIndividualLetterSpacing];
  if not Result then
    Exit;
  if FDocument <> nil then
  begin
    FDocument.BeginUpdate;
    try
      for I := 0 to High(FTextSpacingLayerIndices) do
        if (FTextSpacingLayerIndices[I] > 0) and
          (FTextSpacingLayerIndices[I] < FDocument.LayerCount) and
          (FDocument[FTextSpacingLayerIndices[I]] is
            TScreenLayoutTextLayer) then
          FDocument.SetTextData(FTextSpacingLayerIndices[I],
            FTextSpacingStartData[I]);
    finally
      FDocument.EndUpdate;
    end;
  end;
  EndDrag;
end;

function TVectArtCanvasInteraction.SelectedPathVertexRects: TArray<TRect>;
var I: Integer;
begin
  Result := FPathInteraction.SelectedVertexRects;
  for I := 0 to High(Result) do Result[I] := MapSelectedScreenRect(Result[I]);
end;

function TVectArtCanvasInteraction.SelectedPathPoints: TArray<TPoint>;
var I: Integer;
begin
  Result := FPathInteraction.SelectedPathPoints;
  for I := 0 to High(Result) do Result[I] := MapSelectedScreenPoint(Result[I]);
end;

function TVectArtCanvasInteraction.SelectedPathWidthHandles:
  TArray<TScreenLayoutPathWidthHandle>;
var
  CenterHalf: Integer;
  HandleHalf: Integer;
  I: Integer;
begin
  Result := FPathInteraction.SelectedWidthHandles;
  CenterHalf := 3;
  HandleHalf := 4;
  for I := 0 to High(Result) do
  begin
    Result[I].CenterPoint := MapSelectedScreenPoint(Result[I].CenterPoint);
    Result[I].LeftPoint := MapSelectedScreenPoint(Result[I].LeftPoint);
    Result[I].RightPoint := MapSelectedScreenPoint(Result[I].RightPoint);
    Result[I].CenterRect := Rect(Result[I].CenterPoint.X - CenterHalf,
      Result[I].CenterPoint.Y - CenterHalf,
      Result[I].CenterPoint.X + CenterHalf + 1,
      Result[I].CenterPoint.Y + CenterHalf + 1);
    Result[I].LeftRect := Rect(Result[I].LeftPoint.X - HandleHalf,
      Result[I].LeftPoint.Y - HandleHalf,
      Result[I].LeftPoint.X + HandleHalf + 1,
      Result[I].LeftPoint.Y + HandleHalf + 1);
    Result[I].RightRect := Rect(Result[I].RightPoint.X - HandleHalf,
      Result[I].RightPoint.Y - HandleHalf,
      Result[I].RightPoint.X + HandleHalf + 1,
      Result[I].RightPoint.Y + HandleHalf + 1);
  end;
end;

function TVectArtCanvasInteraction.SelectedPathVertexKind(
  out Kind: TScreenLayoutVertexKind): Boolean;
begin
  Result := FPathStructureEditingEnabled and
    FPathInteraction.SelectedVertexKind(Kind);
end;

function TVectArtCanvasInteraction.SetSelectedPathVertexKind(
  Kind: TScreenLayoutVertexKind): Boolean;
begin
  Result := FPathStructureEditingEnabled and
    FPathInteraction.SetSelectedVertexKind(Kind);
end;

function TVectArtCanvasInteraction.SelectedShapeVertexRects: TArray<TRect>;
var I: Integer;
begin
  Result := FShapeInteraction.SelectedVertexRects;
  for I := 0 to High(Result) do Result[I] := MapSelectedScreenRect(Result[I]);
end;

function TVectArtCanvasInteraction.SelectedShapeVertexKindButtons:
  TArray<TScreenLayoutVertexKindButton>;
var I: Integer;
begin
  Result := nil;
  if FShapeStructureEditingEnabled then
    Result := FShapeInteraction.SelectedVertexKindButtons;
  for I := 0 to High(Result) do Result[I].Bounds := MapSelectedScreenRect(Result[I].Bounds);
end;

function TVectArtCanvasInteraction.SelectedShapeVertexRect(
  out VertexRect: TRect): Boolean;
begin
  Result := FPathInteraction.SelectedVertexRect(VertexRect);
  if not Result then
    Result := FShapeInteraction.SelectedVertexRect(VertexRect);
  if Result then VertexRect := MapSelectedScreenRect(VertexRect);
end;

function TVectArtCanvasInteraction.SelectedShapeBezierHandles(
  out Handles: TScreenLayoutBezierHandles): Boolean;
begin
  Result := FPathStructureEditingEnabled and
    FPathInteraction.SelectedBezierHandles(Handles);
  if not Result and FShapeStructureEditingEnabled then
    Result := FShapeInteraction.SelectedBezierHandles(Handles);
  if Result then
  begin
    Handles.IncomingPoint := MapSelectedScreenPoint(Handles.IncomingPoint);
    Handles.OutgoingPoint := MapSelectedScreenPoint(Handles.OutgoingPoint);
    Handles.VertexPoint := MapSelectedScreenPoint(Handles.VertexPoint);
    Handles.IncomingRect := MapSelectedScreenRect(Handles.IncomingRect);
    Handles.OutgoingRect := MapSelectedScreenRect(Handles.OutgoingRect);
  end;
end;

procedure TVectArtCanvasInteraction.SetVertexStructureEditing(
  PathEnabled, ShapeEnabled: Boolean);
begin
  FPathStructureEditingEnabled := PathEnabled;
  FShapeStructureEditingEnabled := ShapeEnabled;
end;

function TVectArtCanvasInteraction.RoundedRectangleRadiusHandle(
  out HandleRect: TRect): Boolean;
begin
  Result := SelectedRoundedRectangleRadiusHandle(HandleRect);
end;

function TVectArtCanvasInteraction.RoundedRectangleCornerHandles:
  TArray<TScreenLayoutRoundedCornerHandle>;
begin
  Result := SelectedRoundedRectangleCornerHandles;
end;

function TVectArtCanvasInteraction.AxisAlignedResizedBounds(X, Y: Integer;
  RotationDegrees: Single): TRectF;
begin
  Result := ResizeAxisAlignedOuterBounds(FDragStartBounds,
    FDragStartMouse, Point(X, Y), FDragHandle, FZoom, RotationDegrees,
    MIN_RECTANGLE_SIZE);
end;

function TVectArtCanvasInteraction.UniformResizedBounds(
  X, Y: Integer): TRectF;
var
  CurrentLogical: TPointF;
  RotationDegrees: Single;
  StartLogical: TPointF;
begin
  Result := FDragStartBounds;
  if (FDocument = nil) or (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer) then
    Exit;
  RotationDegrees := TScreenLayoutTextLayer(
    FDocument[FDragLayerIndex]).RotationDegrees;
  StartLogical := TPointF.Create(ToLogicalX(FDragStartMouse.X),
    ToLogicalY(FDragStartMouse.Y));
  CurrentLogical := TPointF.Create(ToLogicalX(X), ToLogicalY(Y));
  Result := ResizeUniformBounds(FDragStartBounds, StartLogical,
    CurrentLogical, FDragHandle, RotationDegrees, MIN_RECTANGLE_SIZE);
end;

function TVectArtCanvasInteraction.ResizedBounds(X, Y: Integer): TRectF;
var
  ArcLayer: TScreenLayoutArcLayer;
  CurrentLogical: TPointF;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLayer: TVectArtRectangleLayer;
  RotationDegrees: Single;
  StartLogical: TPointF;
begin
  Result := FDragStartBounds;
  RotationDegrees := 0.0;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutRectangleLineLayer) then
  begin
    RectangleLine := TScreenLayoutRectangleLineLayer(
      FDocument[FDragLayerIndex]);
    RotationDegrees := RectangleLine.RotationDegrees;
  end
  else if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutArcLayer) then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
    RotationDegrees := ArcLayer.RotationDegrees;
  end
  else if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TVectArtRectangleLayer) then
  begin
    RectangleLayer := TVectArtRectangleLayer(FDocument[FDragLayerIndex]);
    RotationDegrees := RectangleLayer.RotationDegrees;
  end;
  if FAxisAlignedSelection and not SameValue(RotationDegrees, 0.0) then
    Exit(AxisAlignedResizedBounds(X, Y, RotationDegrees));
  StartLogical := TPointF.Create(ToLogicalX(FDragStartMouse.X),
    ToLogicalY(FDragStartMouse.Y));
  CurrentLogical := TPointF.Create(ToLogicalX(X), ToLogicalY(Y));
  Result := ResizeRotatedBounds(FDragStartBounds, StartLogical,
    CurrentLogical, FDragHandle, RotationDegrees, MIN_RECTANGLE_SIZE);
end;

end.

// 文字間隔・円弧角度・角丸半径のハンドルを、現在の選択と表示座標から求める。
function PointHitsTextSpacingArrow(const Value, ArrowStart,
  ArrowEnd: TPoint): Boolean;
var
  AlongDistance: Single;
  AxisLength: Single;
  AxisX: Single;
  AxisY: Single;
  CenterX: Single;
  CenterY: Single;
  CrossDistance: Single;
  OffsetX: Single;
  OffsetY: Single;
begin
  AxisX := ArrowEnd.X - ArrowStart.X;
  AxisY := ArrowEnd.Y - ArrowStart.Y;
  AxisLength := Hypot(AxisX, AxisY);
  if AxisLength <= 0 then
    Exit(False);
  AxisX := AxisX / AxisLength;
  AxisY := AxisY / AxisLength;
  CenterX := (ArrowStart.X + ArrowEnd.X) * 0.5;
  CenterY := (ArrowStart.Y + ArrowEnd.Y) * 0.5;
  OffsetX := Value.X - CenterX;
  OffsetY := Value.Y - CenterY;
  AlongDistance := Abs(OffsetX * AxisX + OffsetY * AxisY);
  CrossDistance := Abs(OffsetX * -AxisY + OffsetY * AxisX);
  Result := (AlongDistance <= TEXT_SPACING_HIT_ALONG_HALF_LENGTH) and
    (CrossDistance <= TEXT_SPACING_HIT_CROSS_HALF_LENGTH);
end;

function SameSingleArrays(const Left, Right: TArray<Single>): Boolean;
var
  I: Integer;
begin
  if Length(Left) <> Length(Right) then
    Exit(False);
  for I := 0 to High(Left) do
    if not SameValue(Left[I], Right[I]) then
      Exit(False);
  Result := True;
end;

function TVectArtCanvasInteraction.SelectedTextSpacingHandlesCore(
  out Handles: TScreenLayoutTextSpacingHandles): Boolean;
var
  ArrowCenter: TPointF;
  AxisLength: Single;
  AxisX: Single;
  AxisY: Single;
  BottomCenter: TPointF;
  BottomRight: TPointF;
  Geometry: TVectArtSelectionGeometry;
  I: Integer;
  Layer: TScreenLayoutTextLayer;
  Layout: TScreenLayoutTextLayout;
  LogicalQuad: TVectArtQuad;
  RightCenter: TPointF;
  ScreenQuad: TVectArtScreenQuad;
  Selection: TArray<Integer>;

  function RectCenterPoint(const Value: TRect): TPointF;
  begin
    Result := TPointF.Create((Value.Left + Value.Right) * 0.5,
      (Value.Top + Value.Bottom) * 0.5);
  end;

  procedure BuildArrow(const FirstHandleCenter, SecondHandleCenter: TPointF;
    OutwardDirection: Single; out ArrowStart, ArrowEnd: TPoint;
    out HitRect: TRect);
  var
    CrossX: Single;
    CrossY: Single;
    HitPoint0: TPointF;
    HitPoint1: TPointF;
    HitPoint2: TPointF;
    HitPoint3: TPointF;
  begin
    AxisX := SecondHandleCenter.X - FirstHandleCenter.X;
    AxisY := SecondHandleCenter.Y - FirstHandleCenter.Y;
    AxisLength := Hypot(AxisX, AxisY);
    if AxisLength > 0 then
    begin
      AxisX := AxisX / AxisLength;
      AxisY := AxisY / AxisLength;
    end;
    ArrowCenter := TPointF.Create(
      (FirstHandleCenter.X + SecondHandleCenter.X) * 0.5 +
        -AxisY * OutwardDirection * TEXT_SPACING_ARROW_OUTSIDE_OFFSET,
      (FirstHandleCenter.Y + SecondHandleCenter.Y) * 0.5 +
        AxisX * OutwardDirection * TEXT_SPACING_ARROW_OUTSIDE_OFFSET);
    ArrowStart := Point(
      Round(ArrowCenter.X - AxisX * TEXT_SPACING_ARROW_HALF_LENGTH),
      Round(ArrowCenter.Y - AxisY * TEXT_SPACING_ARROW_HALF_LENGTH));
    ArrowEnd := Point(
      Round(ArrowCenter.X + AxisX * TEXT_SPACING_ARROW_HALF_LENGTH),
      Round(ArrowCenter.Y + AxisY * TEXT_SPACING_ARROW_HALF_LENGTH));
    CrossX := -AxisY;
    CrossY := AxisX;
    HitPoint0 := TPointF.Create(ArrowCenter.X - AxisX *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH - CrossX *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH, ArrowCenter.Y - AxisY *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH - CrossY *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH);
    HitPoint1 := TPointF.Create(ArrowCenter.X + AxisX *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH - CrossX *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH, ArrowCenter.Y + AxisY *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH - CrossY *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH);
    HitPoint2 := TPointF.Create(ArrowCenter.X + AxisX *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH + CrossX *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH, ArrowCenter.Y + AxisY *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH + CrossY *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH);
    HitPoint3 := TPointF.Create(ArrowCenter.X - AxisX *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH + CrossX *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH, ArrowCenter.Y - AxisY *
      TEXT_SPACING_HIT_ALONG_HALF_LENGTH + CrossY *
      TEXT_SPACING_HIT_CROSS_HALF_LENGTH);
    HitRect := Rect(Floor(Min(Min(HitPoint0.X, HitPoint1.X),
      Min(HitPoint2.X, HitPoint3.X))),
      Floor(Min(Min(HitPoint0.Y, HitPoint1.Y),
      Min(HitPoint2.Y, HitPoint3.Y))),
      Ceil(Max(Max(HitPoint0.X, HitPoint1.X),
      Max(HitPoint2.X, HitPoint3.X))) + 1,
      Ceil(Max(Max(HitPoint0.Y, HitPoint1.Y),
      Max(HitPoint2.Y, HitPoint3.Y))) + 1);
  end;
begin
  Handles := Default(TScreenLayoutTextSpacingHandles);
  Result := False;
  if (FDocument = nil) or (FZoom <= 0) or
    (FDocument.SelectionCount = 0) or (FDocument.SelectedIndex <= 0) or
    SelectionHasDisplayTransform(FDocument) or
    not (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextLayer) or
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextPathLayer) then
    Exit;
  Selection := FDocument.GetSelectedLayerIndices;
  for I := 0 to High(Selection) do
    if not (FDocument[Selection[I]] is TScreenLayoutTextLayer) or
      FDocument[Selection[I]].Locked then
      Exit;
  Layer := TScreenLayoutTextLayer(FDocument[FDocument.SelectedIndex]);
  Layout := BuildScreenLayoutTextLayout(Layer.Text, Layer.FontFamily,
    Layer.FontSize, Layer.WrapWidth, Layer.FontStyle,
    Layer.LetterSpacingRatio, Layer.LineSpacingRatio,
    Layer.IndividualLetterSpacingRatios);
  LogicalQuad := RectangleCorners(Layer.Bounds, Layer.RotationDegrees);
  for I := 0 to High(ScreenQuad) do
    ScreenQuad[I] := Point(ToScreenX(LogicalQuad[I].X),
      ToScreenY(LogicalQuad[I].Y));
  Geometry := BuildRotatedSelectionGeometry(ScreenQuad,
    SelectionFrameOffset(0, FZoom));
  BottomCenter := RectCenterPoint(Geometry.Handles[vshBottom]);
  BottomRight := RectCenterPoint(Geometry.Handles[vshBottomRight]);
  RightCenter := RectCenterPoint(Geometry.Handles[vshRight]);
  BuildArrow(BottomCenter, BottomRight, 1, Handles.LetterLineStart,
    Handles.LetterLineEnd, Handles.LetterHandle);
  BuildArrow(RightCenter, BottomRight, -1, Handles.LineLineStart,
    Handles.LineLineEnd, Handles.LineHandle);
  Handles.HasLineSpacing := Length(Layout.Lines) > 1;
  Result := True;
end;

function TVectArtCanvasInteraction.SelectedTextSpacingHandles(
  out Handles: TScreenLayoutTextSpacingHandles): Boolean;
begin
  Result := SelectedTextSpacingHandlesCore(Handles);
end;

function TVectArtCanvasInteraction.SelectedTextIndividualSpacingHandlesCore:
  TArray<TScreenLayoutTextIndividualSpacingHandle>;
const
  ARROW_HALF_LENGTH = 7.0;
  ARROW_OUTSIDE_FRAME_GAP = 12.0;
  HIT_HALF_SIZE = 8;
var
  ArrowCenter: TPointF;
  AxisLength: Single;
  AxisX: Single;
  AxisY: Single;
  BoundaryX: Single;
  Center: TPointF;
  CharacterIndex: Integer;
  CharacterLength: Integer;
  Font: ISkFont;
  GapIndex: Integer;
  GapWidth: Single;
  IndividualRatios: TArray<Single>;
  Layer: TScreenLayoutTextLayer;
  Layout: TScreenLayoutTextLayout;
  LocalPoint: TPointF;
  OutsideOffset: Single;
  ScreenPoint: TPointF;
  ScaleX: Single;
  UnitText: string;
begin
  Result := nil;
  if (FDocument = nil) or (FZoom <= 0) or
    (FDocument.SelectionCount <> 1) or (FDocument.SelectedIndex <= 0) or
    SelectionHasDisplayTransform(FDocument) or
    not (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextLayer) or
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextPathLayer) or
    FDocument[FDocument.SelectedIndex].Locked then
    Exit;
  Layer := TScreenLayoutTextLayer(FDocument[FDocument.SelectedIndex]);
  IndividualRatios := Layer.IndividualLetterSpacingRatios;
  Layout := BuildScreenLayoutTextLayout(Layer.Text, Layer.FontFamily,
    Layer.FontSize, Layer.WrapWidth, Layer.FontStyle,
    Layer.LetterSpacingRatio, Layer.LineSpacingRatio, IndividualRatios);
  if (Length(Layout.Lines) <> 1) or (Layout.Lines[0] = '') or
    (Layout.Width <= 0) then
    Exit;
  CharacterIndex := 1;
  GapIndex := 0;
  while CharacterIndex <= Length(Layout.Lines[0]) do
  begin
    Inc(GapIndex);
    Inc(CharacterIndex, ScreenLayoutTextUnitLengthAt(Layout.Lines[0],
      CharacterIndex));
  end;
  if GapIndex < 2 then
    Exit;
  SetLength(Result, GapIndex - 1);
  Font := CreateScreenLayoutTextFont(Layer.FontFamily, Layer.FontSize,
    Layer.FontStyle);
  ScaleX := Layer.Bounds.Width / Layout.Width;
  Center := Layer.Bounds.CenterPoint;
  OutsideOffset := SelectionFrameOffset(0, FZoom) +
    ARROW_OUTSIDE_FRAME_GAP;
  BoundaryX := 0;
  CharacterIndex := 1;
  GapIndex := 0;
  while (CharacterIndex <= Length(Layout.Lines[0])) and
    (GapIndex < Length(Result)) do
  begin
    CharacterLength := ScreenLayoutTextUnitLengthAt(Layout.Lines[0],
      CharacterIndex);
    UnitText := Copy(Layout.Lines[0], CharacterIndex, CharacterLength);
    BoundaryX := BoundaryX + Font.MeasureText(UnitText);
    GapWidth := Layer.FontSize * Layer.LetterSpacingRatio;
    if GapIndex < Length(IndividualRatios) then
      GapWidth := GapWidth + Layer.FontSize * IndividualRatios[GapIndex];
    LocalPoint := TPointF.Create(Layer.Bounds.Left +
      (BoundaryX + GapWidth * 0.5) * ScaleX, Layer.Bounds.Bottom);
    LocalPoint := RotatePointAround(LocalPoint, Center,
      Layer.RotationDegrees);
    ScreenPoint := TPointF.Create(ToScreenX(LocalPoint.X),
      ToScreenY(LocalPoint.Y));
    AxisX := Cos(DegToRad(Layer.RotationDegrees));
    AxisY := Sin(DegToRad(Layer.RotationDegrees));
    AxisLength := Hypot(AxisX, AxisY);
    if AxisLength <= 0 then
      Exit(nil);
    AxisX := AxisX / AxisLength;
    AxisY := AxisY / AxisLength;
    ArrowCenter := TPointF.Create(ScreenPoint.X - AxisY *
      OutsideOffset, ScreenPoint.Y + AxisX * OutsideOffset);
    Result[GapIndex].GapIndex := GapIndex;
    Result[GapIndex].LineStart := Point(
      Round(ArrowCenter.X - AxisX * ARROW_HALF_LENGTH),
      Round(ArrowCenter.Y - AxisY * ARROW_HALF_LENGTH));
    Result[GapIndex].LineEnd := Point(
      Round(ArrowCenter.X + AxisX * ARROW_HALF_LENGTH),
      Round(ArrowCenter.Y + AxisY * ARROW_HALF_LENGTH));
    Result[GapIndex].HitRect := Rect(Round(ArrowCenter.X) - HIT_HALF_SIZE,
      Round(ArrowCenter.Y) - HIT_HALF_SIZE,
      Round(ArrowCenter.X) + HIT_HALF_SIZE + 1,
      Round(ArrowCenter.Y) + HIT_HALF_SIZE + 1);
    BoundaryX := BoundaryX + GapWidth;
    Inc(GapIndex);
    Inc(CharacterIndex, CharacterLength);
  end;
end;

function TVectArtCanvasInteraction.SelectedTextIndividualSpacingHandles:
  TArray<TScreenLayoutTextIndividualSpacingHandle>;
begin
  Result := SelectedTextIndividualSpacingHandlesCore;
end;

function TVectArtCanvasInteraction.TextSpacingDragValue(
  out IsLetterSpacing: Boolean; out Ratio: Single): Boolean;
var
  Layer: TScreenLayoutTextLayer;
begin
  IsLetterSpacing := FDragMode = vcdmTextLetterSpacing;
  Ratio := 0;
  Result := (FDragMode in [vcdmTextLetterSpacing,
    vcdmTextLineSpacing]) and (FDocument <> nil) and
    (FDragLayerIndex > 0) and (FDragLayerIndex < FDocument.LayerCount) and
    (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer);
  if not Result then
    Exit;
  Layer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
  if IsLetterSpacing then
    Ratio := Layer.LetterSpacingRatio
  else
    Ratio := Layer.LineSpacingRatio;
end;

function TVectArtCanvasInteraction.IndividualTextSpacingDragValue(
  out GapIndex: Integer; out Ratio: Single): Boolean;
var
  Ratios: TArray<Single>;
  Layer: TScreenLayoutTextLayer;
begin
  GapIndex := FTextSpacingGapIndex;
  Ratio := 0;
  Result := (FDragMode = vcdmTextIndividualLetterSpacing) and
    (FDocument <> nil) and (FDragLayerIndex > 0) and
    (FDragLayerIndex < FDocument.LayerCount) and
    (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer);
  if not Result then
    Exit;
  Layer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
  Ratios := Layer.IndividualLetterSpacingRatios;
  if (GapIndex >= 0) and (GapIndex < Length(Ratios)) then
    Ratio := Layer.LetterSpacingRatio + Ratios[GapIndex]
  else
    Ratio := Layer.LetterSpacingRatio;
end;

function TVectArtCanvasInteraction.SelectedArcAngleHandlesCore(
  out Handles: TScreenLayoutArcAngleHandles): Boolean;
var
  ArcLayer: TScreenLayoutArcLayer;
  Bounds: TRectF;
  EndPoint: TPointF;
  HalfSize: Integer;
  RotationDegrees: Single;
  ShapeLayer: TScreenLayoutEllipseArcShapeLayer;
  StartAngleDegrees: Single;
  StartPoint: TPointF;
  SweepAngleDegrees: Single;
begin
  Handles.StartHandle := TRect.Empty;
  Handles.EndHandle := TRect.Empty;
  Result := (FDocument <> nil) and (FZoom > 0) and
    (FDocument.SelectionCount = 1) and (FDocument.SelectedIndex > 0) and
    not SelectionHasDisplayTransform(FDocument) and
    ((FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) or
     (FDocument[FDocument.SelectedIndex] is
       TScreenLayoutEllipseArcShapeLayer));
  if not Result then
    Exit;
  if FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDocument.SelectedIndex]);
    Bounds := ArcLayer.Bounds;
    RotationDegrees := ArcLayer.RotationDegrees;
    StartAngleDegrees := ArcLayer.StartAngleDegrees;
    SweepAngleDegrees := ArcLayer.SweepAngleDegrees;
  end
  else
  begin
    ShapeLayer := TScreenLayoutEllipseArcShapeLayer(
      FDocument[FDocument.SelectedIndex]);
    Bounds := ShapeLayer.Bounds;
    RotationDegrees := ShapeLayer.RotationDegrees;
    StartAngleDegrees := ShapeLayer.StartAngleDegrees;
    SweepAngleDegrees := ShapeLayer.SweepAngleDegrees;
  end;
  StartPoint := ScreenLayoutEllipsePoint(Bounds, RotationDegrees,
    StartAngleDegrees);
  EndPoint := ScreenLayoutArcEndPoint(Bounds, RotationDegrees,
    StartAngleDegrees, SweepAngleDegrees);
  HalfSize := ARC_ANGLE_HANDLE_SIZE div 2;
  Handles.StartHandle := Rect(ToScreenX(StartPoint.X) - HalfSize,
    ToScreenY(StartPoint.Y) - HalfSize,
    ToScreenX(StartPoint.X) - HalfSize + ARC_ANGLE_HANDLE_SIZE,
    ToScreenY(StartPoint.Y) - HalfSize + ARC_ANGLE_HANDLE_SIZE);
  Handles.EndHandle := Rect(ToScreenX(EndPoint.X) - HalfSize,
    ToScreenY(EndPoint.Y) - HalfSize,
    ToScreenX(EndPoint.X) - HalfSize + ARC_ANGLE_HANDLE_SIZE,
    ToScreenY(EndPoint.Y) - HalfSize + ARC_ANGLE_HANDLE_SIZE);
end;

function TVectArtCanvasInteraction.SelectedArcAngleHandles(
  out Handles: TScreenLayoutArcAngleHandles): Boolean;
begin
  Result := SelectedArcAngleHandlesCore(Handles);
end;

function TVectArtCanvasInteraction.SelectedRoundedRectangleRadiusHandle(
  out HandleRect: TRect): Boolean;
var
  Bounds: TRectF;
  Center: TPointF;
  HandlePoint: TPointF;
  HalfSize: Integer;
  Inset: Single;
  Radii: TScreenLayoutCornerRadii;
  RotationDegrees: Single;
begin
  HandleRect := TRect.Empty;
  Result := (FDocument <> nil) and (FZoom > 0) and
    (FDocument.SelectionCount = 1) and (FDocument.SelectedIndex > 0) and
    not SelectionHasDisplayTransform(FDocument) and
    RoundedRectangleValues(FDocument[FDocument.SelectedIndex], Bounds,
      Radii, RotationDegrees);
  if not Result then
    Exit;
  Inset := ROUNDED_RADIUS_HANDLE_MIN_OFFSET / FZoom;
  Inset := Min(Inset, Bounds.Height * 0.5);
  Center := TPointF.Create((Bounds.Left + Bounds.Right) * 0.5,
    (Bounds.Top + Bounds.Bottom) * 0.5);
  HandlePoint := RotatePointAround(TPointF.Create(Center.X,
    Bounds.Top + Inset), Center, RotationDegrees);
  HalfSize := ROUNDED_RADIUS_HANDLE_SIZE div 2;
  HandleRect := Rect(ToScreenX(HandlePoint.X) - HalfSize,
    ToScreenY(HandlePoint.Y) - HalfSize,
    ToScreenX(HandlePoint.X) - HalfSize + ROUNDED_RADIUS_HANDLE_SIZE,
    ToScreenY(HandlePoint.Y) - HalfSize + ROUNDED_RADIUS_HANDLE_SIZE);
end;

function TVectArtCanvasInteraction.SelectedRoundedRectangleCornerHandles:
  TArray<TScreenLayoutRoundedCornerHandle>;
var
  Bounds: TRectF;
  Center: TPointF;
  Corner: TScreenLayoutRoundedCorner;
  DisplayRadius: Single;
  HandlePoint: TPointF;
  HalfSize: Integer;
  Radii: TScreenLayoutCornerRadii;
  Radius: Single;
  RotationDegrees: Single;
begin
  SetLength(Result, 0);
  if (FDocument = nil) or (FZoom <= 0) or
    (FDocument.SelectionCount <> 1) or (FDocument.SelectedIndex <= 0) or
    SelectionHasDisplayTransform(FDocument) or
    not RoundedRectangleValues(FDocument[FDocument.SelectedIndex], Bounds,
      Radii, RotationDegrees) then
    Exit;
  Center := TPointF.Create((Bounds.Left + Bounds.Right) * 0.5,
    (Bounds.Top + Bounds.Bottom) * 0.5);
  HalfSize := ROUNDED_CORNER_HANDLE_SIZE div 2;
  SetLength(Result, 4);
  for Corner := slrcTopLeft to slrcBottomLeft do
  begin
    case Corner of
      slrcTopLeft: Radius := Radii.TopLeft;
      slrcTopRight: Radius := Radii.TopRight;
      slrcBottomRight: Radius := Radii.BottomRight;
    else
      Radius := Radii.BottomLeft;
    end;
    DisplayRadius := Max(Radius,
      ROUNDED_CORNER_HANDLE_MIN_OFFSET / FZoom);
    DisplayRadius := Min(DisplayRadius,
      Min(Bounds.Width, Bounds.Height));
    case Corner of
      slrcTopLeft:
        HandlePoint := TPointF.Create(Bounds.Left + DisplayRadius,
          Bounds.Top + DisplayRadius);
      slrcTopRight:
        HandlePoint := TPointF.Create(Bounds.Right - DisplayRadius,
          Bounds.Top + DisplayRadius);
      slrcBottomRight:
        HandlePoint := TPointF.Create(Bounds.Right - DisplayRadius,
          Bounds.Bottom - DisplayRadius);
    else
      HandlePoint := TPointF.Create(Bounds.Left + DisplayRadius,
        Bounds.Bottom - DisplayRadius);
    end;
    HandlePoint := RotatePointAround(HandlePoint, Center,
      RotationDegrees);
    Result[Ord(Corner) - 1].Bounds := Rect(
      ToScreenX(HandlePoint.X) - HalfSize,
      ToScreenY(HandlePoint.Y) - HalfSize,
      ToScreenX(HandlePoint.X) - HalfSize + ROUNDED_CORNER_HANDLE_SIZE,
      ToScreenY(HandlePoint.Y) - HalfSize + ROUNDED_CORNER_HANDLE_SIZE);
    Result[Ord(Corner) - 1].Corner := Corner;
    Result[Ord(Corner) - 1].Selected :=
      Corner = FSelectedRoundedCorner;
  end;
end;

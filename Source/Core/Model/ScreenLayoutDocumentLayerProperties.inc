// 図形、線、画像、文字の編集値を適用し、変更があった場合に文書から通知する。
procedure TVectArtDocument.SetRectangleBounds(Index: Integer;
  const Value: TRectF);
var
  CurrentBounds: TRectF;
  RectangleLayer: TVectArtRectangleLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtRectangleLayer) then
    Exit;
  RectangleLayer := TVectArtRectangleLayer(FLayers[Index]);
  CurrentBounds := RectangleLayer.Bounds;
  if SameValue(CurrentBounds.Left, Value.Left) and
    SameValue(CurrentBounds.Top, Value.Top) and
    SameValue(CurrentBounds.Right, Value.Right) and
    SameValue(CurrentBounds.Bottom, Value.Bottom) then
    Exit;
  RectangleLayer.Bounds := Value;
  if RectangleLayer is TScreenLayoutRoundedRectangleLayer then
    TScreenLayoutRoundedRectangleLayer(RectangleLayer).CornerRadii :=
      ClampScreenLayoutCornerRadii(Value,
        TScreenLayoutRoundedRectangleLayer(RectangleLayer).CornerRadii);
  Changed;
end;

procedure TVectArtDocument.SetRoundedRectangleCornerRadii(Index: Integer;
  const Value: TScreenLayoutCornerRadii);
var
  NewValue: TScreenLayoutCornerRadii;
  RoundedLayer: TScreenLayoutRoundedRectangleLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutRoundedRectangleLayer) then
    Exit;
  RoundedLayer := TScreenLayoutRoundedRectangleLayer(FLayers[Index]);
  NewValue := ClampScreenLayoutCornerRadii(RoundedLayer.Bounds, Value);
  if SameValue(RoundedLayer.CornerRadii.TopLeft, NewValue.TopLeft) and
    SameValue(RoundedLayer.CornerRadii.TopRight, NewValue.TopRight) and
    SameValue(RoundedLayer.CornerRadii.BottomRight, NewValue.BottomRight) and
    SameValue(RoundedLayer.CornerRadii.BottomLeft, NewValue.BottomLeft) then
    Exit;
  RoundedLayer.CornerRadii := NewValue;
  Changed;
end;

procedure TVectArtDocument.SetRectangleFillColor(Index: Integer;
  Value: TColor);
var
  RectangleLayer: TVectArtRectangleLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtRectangleLayer) then
    Exit;
  RectangleLayer := TVectArtRectangleLayer(FLayers[Index]);
  if RectangleLayer.FillColor = Value then
    Exit;
  RectangleLayer.FillColor := Value;
  Changed;
end;

procedure TVectArtDocument.SetRectangleRotation(Index: Integer;
  Value: Single);
var
  NewValue: Single;
  RectangleLayer: TVectArtRectangleLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtRectangleLayer) then
    Exit;
  RectangleLayer := TVectArtRectangleLayer(FLayers[Index]);
  NewValue := NormalizeAngleDegrees(Value);
  if SameValue(RectangleLayer.RotationDegrees, NewValue) then
    Exit;
  RectangleLayer.RotationDegrees := NewValue;
  Changed;
end;

procedure TVectArtDocument.SetRectangleLineBounds(Index: Integer;
  const Value: TRectF);
var
  CurrentBounds: TRectF;
  LineLayer: TScreenLayoutRectangleLineLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutRectangleLineLayer) then
    Exit;
  LineLayer := TScreenLayoutRectangleLineLayer(FLayers[Index]);
  CurrentBounds := LineLayer.Bounds;
  if SameValue(CurrentBounds.Left, Value.Left) and
    SameValue(CurrentBounds.Top, Value.Top) and
    SameValue(CurrentBounds.Right, Value.Right) and
    SameValue(CurrentBounds.Bottom, Value.Bottom) then
    Exit;
  LineLayer.Bounds := Value;
  if LineLayer is TScreenLayoutRoundedRectangleLineLayer then
    TScreenLayoutRoundedRectangleLineLayer(LineLayer).CornerRadii :=
      ClampScreenLayoutCornerRadii(Value,
        TScreenLayoutRoundedRectangleLineLayer(LineLayer).CornerRadii);
  Changed;
end;

procedure TVectArtDocument.SetRoundedRectangleLineCornerRadii(Index: Integer;
  const Value: TScreenLayoutCornerRadii);
var
  LineLayer: TScreenLayoutRoundedRectangleLineLayer;
  NewValue: TScreenLayoutCornerRadii;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutRoundedRectangleLineLayer) then
    Exit;
  LineLayer := TScreenLayoutRoundedRectangleLineLayer(FLayers[Index]);
  NewValue := ClampScreenLayoutCornerRadii(LineLayer.Bounds, Value);
  if SameValue(LineLayer.CornerRadii.TopLeft, NewValue.TopLeft) and
    SameValue(LineLayer.CornerRadii.TopRight, NewValue.TopRight) and
    SameValue(LineLayer.CornerRadii.BottomRight, NewValue.BottomRight) and
    SameValue(LineLayer.CornerRadii.BottomLeft, NewValue.BottomLeft) then
    Exit;
  LineLayer.CornerRadii := NewValue;
  Changed;
end;

procedure TVectArtDocument.SetRectangleLineRotation(Index: Integer;
  Value: Single);
var
  LineLayer: TScreenLayoutRectangleLineLayer;
  NewValue: Single;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutRectangleLineLayer) then
    Exit;
  LineLayer := TScreenLayoutRectangleLineLayer(FLayers[Index]);
  NewValue := NormalizeAngleDegrees(Value);
  if SameValue(LineLayer.RotationDegrees, NewValue) then
    Exit;
  LineLayer.RotationDegrees := NewValue;
  Changed;
end;

procedure TVectArtDocument.SetRectangleLineStroke(Index: Integer;
  Color: TColor; Width: Single; Style: TVectArtMifStrokeStyle);
var
  LineLayer: TScreenLayoutRectangleLineLayer;
  NewWidth: Single;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutRectangleLineLayer) then
    Exit;
  LineLayer := TScreenLayoutRectangleLineLayer(FLayers[Index]);
  NewWidth := Max(Width, 0.1);
  if (LineLayer.StrokeColor = Color) and
    SameValue(LineLayer.StrokeWidth, NewWidth) and
    (LineLayer.StrokeStyle = Style) then
    Exit;
  LineLayer.StrokeColor := Color;
  LineLayer.StrokeWidth := NewWidth;
  LineLayer.StrokeStyle := Style;
  Changed;
end;

procedure TVectArtDocument.SetArcBounds(Index: Integer;
  const Value: TRectF);
var
  ArcLayer: TScreenLayoutArcLayer;
  CurrentBounds: TRectF;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutArcLayer) then
    Exit;
  ArcLayer := TScreenLayoutArcLayer(FLayers[Index]);
  CurrentBounds := ArcLayer.Bounds;
  if SameValue(CurrentBounds.Left, Value.Left) and
    SameValue(CurrentBounds.Top, Value.Top) and
    SameValue(CurrentBounds.Right, Value.Right) and
    SameValue(CurrentBounds.Bottom, Value.Bottom) then
    Exit;
  ArcLayer.Bounds := Value;
  Changed;
end;

procedure TVectArtDocument.SetArcAngles(Index: Integer; StartAngleDegrees,
  SweepAngleDegrees: Single);
var
  ArcLayer: TScreenLayoutArcLayer;
  NewStartAngle: Single;
  NewSweepAngle: Single;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutArcLayer) then
    Exit;
  ArcLayer := TScreenLayoutArcLayer(FLayers[Index]);
  NewStartAngle := NormalizeScreenLayoutEllipseAngleDegrees(
    StartAngleDegrees);
  NewSweepAngle := EnsureRange(SweepAngleDegrees, 0.0, 360.0);
  if SameValue(ArcLayer.StartAngleDegrees, NewStartAngle) and
    SameValue(ArcLayer.SweepAngleDegrees, NewSweepAngle) then
    Exit;
  ArcLayer.StartAngleDegrees := NewStartAngle;
  ArcLayer.SweepAngleDegrees := NewSweepAngle;
  Changed;
end;

procedure TVectArtDocument.SetArcLineCap(Index: Integer;
  Value: TVectArtLineCap);
var
  ArcLayer: TScreenLayoutArcLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutArcLayer) then
    Exit;
  ArcLayer := TScreenLayoutArcLayer(FLayers[Index]);
  if ArcLayer.LineCap = Value then
    Exit;
  ArcLayer.LineCap := Value;
  Changed;
end;

procedure TVectArtDocument.SetArcRotation(Index: Integer; Value: Single);
var
  ArcLayer: TScreenLayoutArcLayer;
  NewValue: Single;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutArcLayer) then
    Exit;
  ArcLayer := TScreenLayoutArcLayer(FLayers[Index]);
  NewValue := NormalizeAngleDegrees(Value);
  if SameValue(ArcLayer.RotationDegrees, NewValue) then
    Exit;
  ArcLayer.RotationDegrees := NewValue;
  Changed;
end;

procedure TVectArtDocument.SetEllipseArcShapeAngles(Index: Integer;
  StartAngleDegrees, SweepAngleDegrees: Single);
var
  NewStartAngle: Single;
  NewSweepAngle: Single;
  ShapeLayer: TScreenLayoutEllipseArcShapeLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutEllipseArcShapeLayer) then
    Exit;
  ShapeLayer := TScreenLayoutEllipseArcShapeLayer(FLayers[Index]);
  NewStartAngle := NormalizeScreenLayoutEllipseAngleDegrees(
    StartAngleDegrees);
  NewSweepAngle := EnsureRange(SweepAngleDegrees, 0.0, 360.0);
  if SameValue(ShapeLayer.StartAngleDegrees, NewStartAngle) and
    SameValue(ShapeLayer.SweepAngleDegrees, NewSweepAngle) then
    Exit;
  ShapeLayer.StartAngleDegrees := NewStartAngle;
  ShapeLayer.SweepAngleDegrees := NewSweepAngle;
  Changed;
end;

procedure TVectArtDocument.SetArcStroke(Index: Integer; Color: TColor;
  Width: Single; Style: TVectArtMifStrokeStyle);
var
  ArcLayer: TScreenLayoutArcLayer;
  NewWidth: Single;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutArcLayer) then
    Exit;
  ArcLayer := TScreenLayoutArcLayer(FLayers[Index]);
  NewWidth := Max(Width, 0.1);
  if (ArcLayer.StrokeColor = Color) and
    SameValue(ArcLayer.StrokeWidth, NewWidth) and
    (ArcLayer.StrokeStyle = Style) then
    Exit;
  ArcLayer.StrokeColor := Color;
  ArcLayer.StrokeWidth := NewWidth;
  ArcLayer.StrokeStyle := Style;
  Changed;
end;

procedure TVectArtDocument.SetImagePoints(Index: Integer;
  const Points: TVectArtImagePoints);
var
  ImageLayer: TVectArtImageLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtImageLayer) then
    Exit;
  ImageLayer := TVectArtImageLayer(FLayers[Index]);
  ImageLayer.Points := Points;
  Changed;
end;

procedure TVectArtDocument.SetTextData(Index: Integer;
  const Data: TScreenLayoutTextData);
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutTextLayer) then
    Exit;
  SetTextLayerData(TScreenLayoutTextLayer(FLayers[Index]), Data);
end;

procedure TVectArtDocument.SetTextLayerData(Layer: TScreenLayoutTextLayer;
  const Data: TScreenLayoutTextData);
begin
  if Layer = nil then
    Exit;
  Layer.Alignment := Data.Alignment;
  Layer.Bounds := Data.Bounds;
  Layer.FillColor := Data.TextColor;
  Layer.FontFamily := Data.FontFamily;
  Layer.FontSize := Max(Data.FontSize, 1.0);
  Layer.FontStyle := Data.FontStyle;
  Layer.Text := Data.Text;
  if Layer is TScreenLayoutTextPathLayer then
  begin
    TScreenLayoutTextPathLayer(Layer).Attachment :=
      Data.TextPathAttachment;
    TScreenLayoutTextPathLayer(Layer).CharacterPathOffsets :=
      Data.CharacterPathOffsets;
    TScreenLayoutTextPathLayer(Layer).CharacterPositionManual :=
      Data.CharacterPositionManual;
    TScreenLayoutTextPathLayer(Layer).CharacterScales :=
      Data.CharacterScales;
  end;
  if Layer is TScreenLayoutTextPathLayer then
    Layer.LetterSpacingRatio := 0
  else
    Layer.LetterSpacingRatio := EnsureRange(Data.LetterSpacingRatio,
      SCREEN_LAYOUT_TEXT_LETTER_SPACING_MIN,
      SCREEN_LAYOUT_TEXT_LETTER_SPACING_MAX);
  Layer.LineSpacingRatio := EnsureRange(Data.LineSpacingRatio,
    SCREEN_LAYOUT_TEXT_LINE_SPACING_MIN,
    SCREEN_LAYOUT_TEXT_LINE_SPACING_MAX);
  Layer.Locked := Data.Locked;
  Layer.Name := Data.Name;
  Layer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  Layer.RotationDegrees := Data.RotationDegrees;
  if Layer is TScreenLayoutTextPathLayer then
    Layer.IndividualLetterSpacingRatios := nil
  else
    Layer.IndividualLetterSpacingRatios :=
      Data.IndividualLetterSpacingRatios;
  Layer.TransformMode := Data.TransformMode;
  Layer.Visible := Data.Visible;
  if Layer is TScreenLayoutTextPathLayer then
    Layer.WrapWidth := 0
  else
    Layer.WrapWidth := Max(Data.WrapWidth, 0.0);
  Changed;
end;

procedure TVectArtDocument.SetPathVertices(Index: Integer;
  const Vertices: TArray<TScreenLayoutVertex>);
var
  I: Integer;
  Layer: TVectArtLayer;
  OldVertices: TArray<TScreenLayoutVertex>;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not FLayers[Index].SupportsPathEditing then
    Exit;
  Layer := FLayers[Index];
  OldVertices := Layer.EditablePathVertices;
  if Length(OldVertices) = Length(Vertices) then
  begin
    if Length(Vertices) = 0 then
      Exit;
    for I := 0 to High(Vertices) do
      if not SameValue(OldVertices[I].Position.X, Vertices[I].Position.X) or
        not SameValue(OldVertices[I].Position.Y, Vertices[I].Position.Y) or
        not SameValue(OldVertices[I].IncomingControl.X,
          Vertices[I].IncomingControl.X) or
        not SameValue(OldVertices[I].IncomingControl.Y,
          Vertices[I].IncomingControl.Y) or
        not SameValue(OldVertices[I].OutgoingControl.X,
          Vertices[I].OutgoingControl.X) or
        not SameValue(OldVertices[I].OutgoingControl.Y,
          Vertices[I].OutgoingControl.Y) or
        (OldVertices[I].OutgoingSegment <> Vertices[I].OutgoingSegment) or
        (OldVertices[I].Kind <> Vertices[I].Kind) then
        Break;
    if I > High(Vertices) then
      Exit;
  end;
  Layer.AssignEditablePathVertices(Vertices);
  Changed;
end;

procedure TVectArtDocument.SetPathLineCap(Index: Integer;
  Value: TVectArtLineCap);
var
  PathLayer: TVectArtPathLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtPathLayer) then
    Exit;
  PathLayer := TVectArtPathLayer(FLayers[Index]);
  if PathLayer.Closed then
    Exit;
  if PathLayer.LineCap = Value then
    Exit;
  PathLayer.LineCap := Value;
  Changed;
end;

procedure TVectArtDocument.SetPathWidthPoints(Index: Integer;
  const WidthPoints: TArray<TScreenLayoutStrokeWidthPoint>);
var
  PathLayer: TVectArtPathLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtPathLayer) then
    Exit;
  PathLayer := TVectArtPathLayer(FLayers[Index]);
  if PathLayer.Closed then
    Exit;
  PathLayer.WidthPoints := WidthPoints;
  Changed;
end;

procedure TVectArtDocument.SetPathStroke(Index: Integer; Color: TColor;
  Width: Single; Style: TVectArtMifStrokeStyle);
var
  NewWidth: Single;
  PathLayer: TVectArtPathLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TVectArtPathLayer) then
    Exit;
  PathLayer := TVectArtPathLayer(FLayers[Index]);
  if PathLayer.Closed then
    Exit;
  NewWidth := Max(Width, 0.0);
  if (PathLayer.StrokeColor = Color) and
    SameValue(PathLayer.StrokeWidth, NewWidth) and
    (PathLayer.MifStrokeStyle = Style) then
    Exit;
  PathLayer.StrokeColor := Color;
  PathLayer.StrokeWidth := NewWidth;
  PathLayer.MifStrokeStyle := Style;
  Changed;
end;

procedure TVectArtDocument.SetShapeContours(Index: Integer;
  const Contours: TArray<TScreenLayoutContour>);
var
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutShapeLayer) then
    Exit;
  ShapeLayer := TScreenLayoutShapeLayer(FLayers[Index]);
  if ShapeContoursEqual(ShapeLayer.FContours, Contours) then
    Exit;
  ShapeLayer.Contours := Contours;
  Changed;
end;

procedure TVectArtDocument.SetShapeFill(Index: Integer; Color: TColor;
  FillRule: TScreenLayoutFillRule);
var
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutShapeLayer) then
    Exit;
  ShapeLayer := TScreenLayoutShapeLayer(FLayers[Index]);
  if (ShapeLayer.FillColor = Color) and
    (ShapeLayer.FillRule = FillRule) then
    Exit;
  ShapeLayer.FillColor := Color;
  ShapeLayer.FillRule := FillRule;
  Changed;
end;

procedure TVectArtDocument.SetShapeStroke(Index: Integer; Color: TColor;
  Width: Single; Style: TVectArtMifStrokeStyle);
var
  NewWidth: Single;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  if (Index <= 0) or (Index >= FLayers.Count) or
    not (FLayers[Index] is TScreenLayoutShapeLayer) then
    Exit;
  ShapeLayer := TScreenLayoutShapeLayer(FLayers[Index]);
  NewWidth := Max(Width, 0.0);
  if (ShapeLayer.StrokeColor = Color) and
    SameValue(ShapeLayer.StrokeWidth, NewWidth) and
    (ShapeLayer.StrokeStyle = Style) then
    Exit;
  ShapeLayer.StrokeColor := Color;
  ShapeLayer.StrokeWidth := NewWidth;
  ShapeLayer.StrokeStyle := Style;
  Changed;
end;

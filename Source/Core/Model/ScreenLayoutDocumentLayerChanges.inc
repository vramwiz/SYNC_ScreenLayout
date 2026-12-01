// レイヤーを積層順に挿入・移動・削除し、選択とUndoに必要な状態を扱う。
function TVectArtDocument.InsertRectangle(Index: Integer;
  const Data: TVectArtRectangleData): Integer;
var
  I: Integer;
  RectangleLayer: TVectArtRectangleLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  RectangleLayer := TVectArtRectangleLayer.Create(Data.Name, Data.Bounds,
    Data.FillColor);
  RectangleLayer.Locked := Data.Locked;
  RectangleLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  RectangleLayer.PaintStyle := Data.PaintStyle;
  RectangleLayer.RotationDegrees := NormalizeAngleDegrees(
    Data.RotationDegrees);
  RectangleLayer.Visible := Data.Visible;
  RectangleLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, RectangleLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertRoundedRectangle(Index: Integer;
  const Data: TScreenLayoutRoundedRectangleData): Integer;
var
  I: Integer;
  RoundedLayer: TScreenLayoutRoundedRectangleLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  RoundedLayer := TScreenLayoutRoundedRectangleLayer.Create(Data.Name,
    Data.Bounds, Data.FillColor, Data.CornerRadii);
  RoundedLayer.Locked := Data.Locked;
  RoundedLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  RoundedLayer.PaintStyle := Data.PaintStyle;
  RoundedLayer.RotationDegrees := NormalizeAngleDegrees(
    Data.RotationDegrees);
  RoundedLayer.Visible := Data.Visible;
  RoundedLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, RoundedLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertEllipse(Index: Integer;
  const Data: TScreenLayoutEllipseData): Integer;
var
  EllipseLayer: TScreenLayoutEllipseLayer;
  I: Integer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  EllipseLayer := TScreenLayoutEllipseLayer.Create(Data.Name, Data.Bounds,
    Data.FillColor);
  EllipseLayer.Locked := Data.Locked;
  EllipseLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  EllipseLayer.PaintStyle := Data.PaintStyle;
  EllipseLayer.RotationDegrees := NormalizeAngleDegrees(
    Data.RotationDegrees);
  EllipseLayer.Visible := Data.Visible;
  EllipseLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, EllipseLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertArc(Index: Integer;
  const Data: TScreenLayoutArcData): Integer;
var
  ArcLayer: TScreenLayoutArcLayer;
  I: Integer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  ArcLayer := TScreenLayoutArcLayer.Create(Data.Name, Data.Bounds);
  ArcLayer.LineCap := Data.LineCap;
  ArcLayer.Locked := Data.Locked;
  ArcLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  ArcLayer.PaintStyle := Data.PaintStyle;
  ArcLayer.RotationDegrees := NormalizeAngleDegrees(Data.RotationDegrees);
  ArcLayer.StartAngleDegrees := NormalizeScreenLayoutEllipseAngleDegrees(
    Data.StartAngleDegrees);
  ArcLayer.StrokeColor := Data.StrokeColor;
  ArcLayer.StrokeStyle := Data.StrokeStyle;
  ArcLayer.StrokeWidth := Max(Data.StrokeWidth, 0.1);
  ArcLayer.SweepAngleDegrees := EnsureRange(Data.SweepAngleDegrees,
    0.0, 360.0);
  ArcLayer.Visible := Data.Visible;
  ArcLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, ArcLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertEllipseArcShape(Index: Integer;
  const Data: TScreenLayoutEllipseArcShapeData): Integer;
var
  I: Integer;
  ShapeLayer: TScreenLayoutEllipseArcShapeLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  ShapeLayer := TScreenLayoutEllipseArcShapeLayer.Create(Data.Name,
    Data.Bounds, Data.FillColor);
  ShapeLayer.Locked := Data.Locked;
  ShapeLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  ShapeLayer.PaintStyle := Data.PaintStyle;
  ShapeLayer.RotationDegrees := NormalizeAngleDegrees(Data.RotationDegrees);
  ShapeLayer.StartAngleDegrees :=
    NormalizeScreenLayoutEllipseAngleDegrees(Data.StartAngleDegrees);
  ShapeLayer.SweepAngleDegrees := EnsureRange(Data.SweepAngleDegrees,
    0.0, 360.0);
  ShapeLayer.Visible := Data.Visible;
  ShapeLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, ShapeLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertRectangleLine(Index: Integer;
  const Data: TScreenLayoutRectangleLineData): Integer;
var
  I: Integer;
  LineLayer: TScreenLayoutRectangleLineLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  LineLayer := TScreenLayoutRectangleLineLayer.Create(Data.Name, Data.Bounds);
  LineLayer.Locked := Data.Locked;
  LineLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  LineLayer.PaintStyle := Data.PaintStyle;
  LineLayer.RotationDegrees := NormalizeAngleDegrees(Data.RotationDegrees);
  LineLayer.StrokeColor := Data.StrokeColor;
  LineLayer.StrokeStyle := Data.StrokeStyle;
  LineLayer.StrokeWidth := Max(Data.StrokeWidth, 0.1);
  LineLayer.Visible := Data.Visible;
  LineLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, LineLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertRoundedRectangleLine(Index: Integer;
  const Data: TScreenLayoutRoundedRectangleLineData): Integer;
var
  I: Integer;
  LineLayer: TScreenLayoutRoundedRectangleLineLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  LineLayer := TScreenLayoutRoundedRectangleLineLayer.Create(Data.Name,
    Data.Bounds, Data.CornerRadii);
  LineLayer.Locked := Data.Locked;
  LineLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  LineLayer.PaintStyle := Data.PaintStyle;
  LineLayer.RotationDegrees := NormalizeAngleDegrees(Data.RotationDegrees);
  LineLayer.StrokeColor := Data.StrokeColor;
  LineLayer.StrokeStyle := Data.StrokeStyle;
  LineLayer.StrokeWidth := Max(Data.StrokeWidth, 0.1);
  LineLayer.Visible := Data.Visible;
  LineLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, LineLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertEllipseLine(Index: Integer;
  const Data: TScreenLayoutEllipseLineData): Integer;
var
  I: Integer;
  LineLayer: TScreenLayoutEllipseLineLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  LineLayer := TScreenLayoutEllipseLineLayer.Create(Data.Name, Data.Bounds);
  LineLayer.Locked := Data.Locked;
  LineLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  LineLayer.PaintStyle := Data.PaintStyle;
  LineLayer.RotationDegrees := NormalizeAngleDegrees(Data.RotationDegrees);
  LineLayer.StrokeColor := Data.StrokeColor;
  LineLayer.StrokeStyle := Data.StrokeStyle;
  LineLayer.StrokeWidth := Max(Data.StrokeWidth, 0.1);
  LineLayer.Visible := Data.Visible;
  LineLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, LineLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertPath(Index: Integer;
  const Data: TVectArtPathData): Integer;
var
  I: Integer;
  PathLayer: TVectArtPathLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  PathLayer := TVectArtPathLayer.Create(Data.Name, Data.Vertices, Data.Closed);
  PathLayer.LineCap := Data.LineCap;
  PathLayer.Locked := Data.Locked;
  PathLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  PathLayer.PaintStyle := Data.PaintStyle;
  PathLayer.StrokeColor := Data.StrokeColor;
  PathLayer.MifStrokeStyle := Data.MifStrokeStyle;
  PathLayer.StrokeWidth := Max(Data.StrokeWidth, 0.0);
  PathLayer.WidthPoints := Data.WidthPoints;
  PathLayer.Visible := Data.Visible;
  PathLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, PathLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertShape(Index: Integer;
  const Data: TScreenLayoutShapeData): Integer;
var
  I: Integer;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  ShapeLayer := TScreenLayoutShapeLayer.Create(Data.Name, Data.Contours);
  ShapeLayer.FillColor := Data.FillColor;
  ShapeLayer.FillRule := Data.FillRule;
  ShapeLayer.Locked := Data.Locked;
  ShapeLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  ShapeLayer.PaintStyle := Data.PaintStyle;
  ShapeLayer.StrokeColor := Data.StrokeColor;
  ShapeLayer.StrokeStyle := Data.StrokeStyle;
  ShapeLayer.StrokeWidth := Max(Data.StrokeWidth, 0.0);
  ShapeLayer.Visible := Data.Visible;
  ShapeLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, ShapeLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertImage(Index: Integer;
  const Data: TVectArtImageData): Integer;
var
  I: Integer;
  ImageLayer: TVectArtImageLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  ImageLayer := TVectArtImageLayer.Create(Data.Name, Data.PngData,
    Data.Points, Data.SourceKind, Data.SourceFileName);
  ImageLayer.Locked := Data.Locked;
  ImageLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  ImageLayer.Visible := Data.Visible;
  ImageLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, ImageLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

function TVectArtDocument.InsertText(Index: Integer;
  const Data: TScreenLayoutTextData): Integer;
var
  I: Integer;
  TextLayer: TScreenLayoutTextLayer;
begin
  Result := EnsureRange(Index, 1, FLayers.Count);
  TextLayer := TScreenLayoutTextLayer.Create(Data.Name, Data.Bounds,
    Data.Text, Data.FontFamily, Data.FontSize, Data.WrapWidth, Data.TextColor);
  TextLayer.Alignment := Data.Alignment;
  TextLayer.FontStyle := Data.FontStyle;
  TextLayer.LetterSpacingRatio := Data.LetterSpacingRatio;
  TextLayer.IndividualLetterSpacingRatios :=
    Data.IndividualLetterSpacingRatios;
  TextLayer.LineSpacingRatio := Data.LineSpacingRatio;
  TextLayer.Locked := Data.Locked;
  TextLayer.Opacity := EnsureRange(Data.Opacity, 0.0, 1.0);
  TextLayer.PaintStyle := Data.PaintStyle;
  TextLayer.RotationDegrees := Data.RotationDegrees;
  TextLayer.TransformMode := Data.TransformMode;
  TextLayer.Visible := Data.Visible;
  TextLayer.Transform := TScreenLayoutTransform.FromArray(Data.Transform);
  FLayers.Insert(Result, TextLayer);
  for I := 0 to FSelectedLayers.Count - 1 do
    if FSelectedLayers[I] >= Result then
      FSelectedLayers[I] := FSelectedLayers[I] + 1;
  if FSelectedIndex >= Result then
    Inc(FSelectedIndex);
  Changed;
end;

procedure TVectArtDocument.MoveLayer(FromIndex, ToIndex: Integer);
var
  I: Integer;
  Layer: TVectArtLayer;
  Selection: TArray<Integer>;
begin
  if (FromIndex <= 0) or (FromIndex >= FLayers.Count) then
    Exit;
  ToIndex := EnsureRange(ToIndex, 1, FLayers.Count - 1);
  if FromIndex = ToIndex then
    Exit;
  Selection := GetSelectedLayerIndices;
  Layer := FLayers.Extract(FLayers[FromIndex]);
  FLayers.Insert(ToIndex, Layer);
  for I := 0 to High(Selection) do
    if Selection[I] = FromIndex then
      Selection[I] := ToIndex
    else if (FromIndex < ToIndex) and (Selection[I] > FromIndex) and
      (Selection[I] <= ToIndex) then
      Dec(Selection[I])
    else if (FromIndex > ToIndex) and (Selection[I] >= ToIndex) and
      (Selection[I] < FromIndex) then
      Inc(Selection[I]);
  SetSelectedLayersCore(Selection, False);
  Changed;
end;

function TVectArtDocument.RemoveRectangle(Index: Integer;
  out Data: TVectArtRectangleData): Boolean;
var
  I: Integer;
  RectangleLayer: TVectArtRectangleLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index].ClassType = TVectArtRectangleLayer);
  if not Result then
    Exit;
  RectangleLayer := TVectArtRectangleLayer(FLayers[Index]);
  Data.Bounds := RectangleLayer.Bounds;
  Data.FillColor := RectangleLayer.FillColor;
  Data.Locked := RectangleLayer.Locked;
  Data.Name := RectangleLayer.Name;
  Data.Opacity := RectangleLayer.Opacity;
  Data.RotationDegrees := RectangleLayer.RotationDegrees;
  Data.Visible := RectangleLayer.Visible;
  Data.Transform := RectangleLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveRoundedRectangle(Index: Integer;
  out Data: TScreenLayoutRoundedRectangleData): Boolean;
var
  I: Integer;
  RoundedLayer: TScreenLayoutRoundedRectangleLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutRoundedRectangleLayer);
  if not Result then
    Exit;
  RoundedLayer := TScreenLayoutRoundedRectangleLayer(FLayers[Index]);
  Data.Bounds := RoundedLayer.Bounds;
  Data.CornerRadii := RoundedLayer.CornerRadii;
  Data.FillColor := RoundedLayer.FillColor;
  Data.Locked := RoundedLayer.Locked;
  Data.Name := RoundedLayer.Name;
  Data.Opacity := RoundedLayer.Opacity;
  Data.RotationDegrees := RoundedLayer.RotationDegrees;
  Data.Visible := RoundedLayer.Visible;
  Data.Transform := RoundedLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveEllipse(Index: Integer;
  out Data: TScreenLayoutEllipseData): Boolean;
var
  EllipseLayer: TScreenLayoutEllipseLayer;
  I: Integer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutEllipseLayer);
  if not Result then
    Exit;
  EllipseLayer := TScreenLayoutEllipseLayer(FLayers[Index]);
  Data.Bounds := EllipseLayer.Bounds;
  Data.FillColor := EllipseLayer.FillColor;
  Data.Locked := EllipseLayer.Locked;
  Data.Name := EllipseLayer.Name;
  Data.Opacity := EllipseLayer.Opacity;
  Data.RotationDegrees := EllipseLayer.RotationDegrees;
  Data.Visible := EllipseLayer.Visible;
  Data.Transform := EllipseLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveArc(Index: Integer;
  out Data: TScreenLayoutArcData): Boolean;
var
  ArcLayer: TScreenLayoutArcLayer;
  I: Integer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutArcLayer);
  if not Result then
    Exit;
  ArcLayer := TScreenLayoutArcLayer(FLayers[Index]);
  Data.Bounds := ArcLayer.Bounds;
  Data.LineCap := ArcLayer.LineCap;
  Data.Locked := ArcLayer.Locked;
  Data.Name := ArcLayer.Name;
  Data.Opacity := ArcLayer.Opacity;
  Data.RotationDegrees := ArcLayer.RotationDegrees;
  Data.StartAngleDegrees := ArcLayer.StartAngleDegrees;
  Data.StrokeColor := ArcLayer.StrokeColor;
  Data.StrokeStyle := ArcLayer.StrokeStyle;
  Data.StrokeWidth := ArcLayer.StrokeWidth;
  Data.SweepAngleDegrees := ArcLayer.SweepAngleDegrees;
  Data.Visible := ArcLayer.Visible;
  Data.Transform := ArcLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveRectangleLine(Index: Integer;
  out Data: TScreenLayoutRectangleLineData): Boolean;
var
  I: Integer;
  LineLayer: TScreenLayoutRectangleLineLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index].ClassType = TScreenLayoutRectangleLineLayer);
  if not Result then
    Exit;
  LineLayer := TScreenLayoutRectangleLineLayer(FLayers[Index]);
  Data.Bounds := LineLayer.Bounds;
  Data.Locked := LineLayer.Locked;
  Data.Name := LineLayer.Name;
  Data.Opacity := LineLayer.Opacity;
  Data.RotationDegrees := LineLayer.RotationDegrees;
  Data.StrokeColor := LineLayer.StrokeColor;
  Data.StrokeStyle := LineLayer.StrokeStyle;
  Data.StrokeWidth := LineLayer.StrokeWidth;
  Data.Visible := LineLayer.Visible;
  Data.Transform := LineLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveRoundedRectangleLine(Index: Integer;
  out Data: TScreenLayoutRoundedRectangleLineData): Boolean;
var
  I: Integer;
  LineLayer: TScreenLayoutRoundedRectangleLineLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutRoundedRectangleLineLayer);
  if not Result then
    Exit;
  LineLayer := TScreenLayoutRoundedRectangleLineLayer(FLayers[Index]);
  Data.Bounds := LineLayer.Bounds;
  Data.CornerRadii := LineLayer.CornerRadii;
  Data.Locked := LineLayer.Locked;
  Data.Name := LineLayer.Name;
  Data.Opacity := LineLayer.Opacity;
  Data.RotationDegrees := LineLayer.RotationDegrees;
  Data.StrokeColor := LineLayer.StrokeColor;
  Data.StrokeStyle := LineLayer.StrokeStyle;
  Data.StrokeWidth := LineLayer.StrokeWidth;
  Data.Visible := LineLayer.Visible;
  Data.Transform := LineLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveEllipseArcShape(Index: Integer;
  out Data: TScreenLayoutEllipseArcShapeData): Boolean;
var
  I: Integer;
  ShapeLayer: TScreenLayoutEllipseArcShapeLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutEllipseArcShapeLayer);
  if not Result then
    Exit;
  ShapeLayer := TScreenLayoutEllipseArcShapeLayer(FLayers[Index]);
  Data.Bounds := ShapeLayer.Bounds;
  Data.FillColor := ShapeLayer.FillColor;
  Data.Locked := ShapeLayer.Locked;
  Data.Name := ShapeLayer.Name;
  Data.Opacity := ShapeLayer.Opacity;
  Data.RotationDegrees := ShapeLayer.RotationDegrees;
  Data.StartAngleDegrees := ShapeLayer.StartAngleDegrees;
  Data.SweepAngleDegrees := ShapeLayer.SweepAngleDegrees;
  Data.Visible := ShapeLayer.Visible;
  Data.Transform := ShapeLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveEllipseLine(Index: Integer;
  out Data: TScreenLayoutEllipseLineData): Boolean;
var
  I: Integer;
  LineLayer: TScreenLayoutEllipseLineLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutEllipseLineLayer);
  if not Result then
    Exit;
  LineLayer := TScreenLayoutEllipseLineLayer(FLayers[Index]);
  Data.Bounds := LineLayer.Bounds;
  Data.Locked := LineLayer.Locked;
  Data.Name := LineLayer.Name;
  Data.Opacity := LineLayer.Opacity;
  Data.RotationDegrees := LineLayer.RotationDegrees;
  Data.StrokeColor := LineLayer.StrokeColor;
  Data.StrokeStyle := LineLayer.StrokeStyle;
  Data.StrokeWidth := LineLayer.StrokeWidth;
  Data.Visible := LineLayer.Visible;
  Data.Transform := LineLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemovePath(Index: Integer;
  out Data: TVectArtPathData): Boolean;
var
  I: Integer;
  PathLayer: TVectArtPathLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TVectArtPathLayer);
  if not Result then
    Exit;
  PathLayer := TVectArtPathLayer(FLayers[Index]);
  Data.Closed := PathLayer.Closed;
  Data.LineCap := PathLayer.LineCap;
  Data.Locked := PathLayer.Locked;
  Data.Name := PathLayer.Name;
  Data.Opacity := PathLayer.Opacity;
  Data.Vertices := PathLayer.Vertices;
  Data.StrokeColor := PathLayer.StrokeColor;
  Data.MifStrokeStyle := PathLayer.MifStrokeStyle;
  Data.StrokeWidth := PathLayer.StrokeWidth;
  Data.WidthPoints := PathLayer.WidthPoints;
  Data.Visible := PathLayer.Visible;
  Data.Transform := PathLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveImage(Index: Integer;
  out Data: TVectArtImageData): Boolean;
var
  I: Integer;
  ImageLayer: TVectArtImageLayer;
  Selection: TList<Integer>;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TVectArtImageLayer);
  if not Result then
    Exit;
  ImageLayer := TVectArtImageLayer(FLayers[Index]);
  Data.Locked := ImageLayer.Locked;
  Data.Name := ImageLayer.Name;
  Data.Opacity := ImageLayer.Opacity;
  Data.PngData := Copy(ImageLayer.PngData);
  Data.Points := ImageLayer.Points;
  Data.SourceFileName := ImageLayer.SourceFileName;
  Data.SourceKind := ImageLayer.SourceKind;
  Data.Visible := ImageLayer.Visible;
  Data.Transform := ImageLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveText(Index: Integer;
  out Data: TScreenLayoutTextData): Boolean;
var
  I: Integer;
  Selection: TList<Integer>;
  TextLayer: TScreenLayoutTextLayer;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutTextLayer);
  if not Result then
    Exit;
  TextLayer := TScreenLayoutTextLayer(FLayers[Index]);
  Data.Alignment := TextLayer.Alignment;
  Data.Bounds := TextLayer.Bounds;
  Data.FontFamily := TextLayer.FontFamily;
  Data.FontSize := TextLayer.FontSize;
  Data.FontStyle := TextLayer.FontStyle;
  Data.IndividualLetterSpacingRatios :=
    TextLayer.IndividualLetterSpacingRatios;
  Data.LetterSpacingRatio := TextLayer.LetterSpacingRatio;
  Data.LineSpacingRatio := TextLayer.LineSpacingRatio;
  Data.Locked := TextLayer.Locked;
  Data.Name := TextLayer.Name;
  Data.Opacity := TextLayer.Opacity;
  Data.RotationDegrees := TextLayer.RotationDegrees;
  Data.Text := TextLayer.Text;
  Data.TextColor := TextLayer.FillColor;
  Data.TransformMode := TextLayer.TransformMode;
  Data.Visible := TextLayer.Visible;
  Data.Transform := TextLayer.Transform.ToArray;
  Data.WrapWidth := TextLayer.WrapWidth;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.RemoveShape(Index: Integer;
  out Data: TScreenLayoutShapeData): Boolean;
var
  I: Integer;
  Selection: TList<Integer>;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  Result := (Index > 0) and (Index < FLayers.Count) and
    (FLayers[Index] is TScreenLayoutShapeLayer);
  if not Result then
    Exit;
  ShapeLayer := TScreenLayoutShapeLayer(FLayers[Index]);
  Data.Contours := ShapeLayer.Contours;
  Data.FillColor := ShapeLayer.FillColor;
  Data.FillRule := ShapeLayer.FillRule;
  Data.Locked := ShapeLayer.Locked;
  Data.Name := ShapeLayer.Name;
  Data.Opacity := ShapeLayer.Opacity;
  Data.StrokeColor := ShapeLayer.StrokeColor;
  Data.StrokeStyle := ShapeLayer.StrokeStyle;
  Data.StrokeWidth := ShapeLayer.StrokeWidth;
  Data.Visible := ShapeLayer.Visible;
  Data.Transform := ShapeLayer.Transform.ToArray;
  FLayers.Delete(Index);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    if (Selection.Count = 0) and (FLayers.Count > 1) then
      Selection.Add(Min(Index, FLayers.Count - 1));
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

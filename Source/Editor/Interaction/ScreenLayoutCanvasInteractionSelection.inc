// 積層順を考慮したレイヤーの当たり判定と、選択枠の共通座標を求める。
function TVectArtCanvasInteraction.HitTestLayer(X, Y: Integer;
  StartIndex: Integer; SelectedOnly: Boolean): Integer;
var
  InverseTransform: TScreenLayoutTransform; HitPoint: TPointF;
  ArcLayer: TScreenLayoutArcLayer;
  Bounds: TRectF;
  I: Integer;
  J: Integer;
  Layer: TVectArtLayer;
  LogicalX: Single;
  LogicalY: Single;
  TopIndex: Integer;
  PathLayer: TVectArtPathLayer;
  PathVertices: TArray<TScreenLayoutVertex>;
  ImageLayer: TVectArtImageLayer;
  ImagePolygon: TArray<TPointF>;
  EllipseLayer: TScreenLayoutEllipseLayer;
  EllipseArcShape: TScreenLayoutEllipseArcShapeLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLineCorners: TVectArtQuad;
  RectangleLayer: TVectArtRectangleLayer;
  ShapeLayer: TScreenLayoutShapeLayer;
  ShapePath: ISkPath;
  TextPathLayer: TScreenLayoutTextPathLayer;
begin
  Result := -1;
  if (FDocument = nil) or (FZoom <= 0) or
    not PtInRect(FCanvasBounds, Point(X, Y)) then
    Exit;
  if StartIndex < 1 then
    TopIndex := FDocument.LayerCount - 1
  else
    TopIndex := Min(StartIndex, FDocument.LayerCount - 1);
  for I := TopIndex downto 1 do
  begin
    Layer := FDocument[I];
    HitPoint := TPointF.Create(ToLogicalX(X),ToLogicalY(Y));
    if Layer.Transform.Inverse(InverseTransform) then HitPoint := InverseTransform.Map(HitPoint);
    LogicalX := HitPoint.X; LogicalY := HitPoint.Y;
    if not Layer.Visible or
      (SelectedOnly and not FDocument.IsLayerSelected(I)) then
      Continue;
    if (Layer is TScreenLayoutGroupLayer) and
      TryGetScreenLayoutLayerBounds(Layer, Bounds) then
    begin
      if Bounds.Contains(TPointF.Create(LogicalX, LogicalY)) then
        Exit(I);
      Continue;
    end;
    if Layer is TScreenLayoutTextPathLayer then
    begin
      TextPathLayer := TScreenLayoutTextPathLayer(Layer);
      if PointInScreenLayoutTextPath(TextPathLayer,
        TPointF.Create(LogicalX, LogicalY)) then
        Exit(I);
      Continue;
    end;
    if Layer is TVectArtImageLayer then
    begin
      ImageLayer := TVectArtImageLayer(Layer);
      SetLength(ImagePolygon, Length(ImageLayer.Points));
      for J := 0 to High(ImageLayer.Points) do
        ImagePolygon[J] := ImageLayer.Points[J];
      if PointInPolygon(TPointF.Create(LogicalX, LogicalY),
        ImagePolygon) then
        Exit(I);
      Continue;
    end;
    if Layer is TScreenLayoutShapeLayer then
    begin
      ShapeLayer := TScreenLayoutShapeLayer(Layer);
      ShapePath := BuildScreenLayoutShapePath(ShapeLayer);
      if ShapePath.Contains(LogicalX, LogicalY) then
        Exit(I);
      Continue;
    end;
    if Layer is TVectArtPathLayer then
    begin
      PathLayer := TVectArtPathLayer(Layer);
      PathVertices := PathLayer.Vertices;
      if PathLayer.Closed and
        PointInPolygon(TPointF.Create(LogicalX, LogicalY),
          FlattenScreenLayoutPathVertices(PathVertices, 24)) then
        Exit(I);
      if not PathLayer.Closed and
        (ScreenLayoutPathDistanceToPoint(PathVertices,
          TPointF.Create(LogicalX, LogicalY)) <=
          Max(PathLayer.StrokeWidth * 0.5, 6 / FZoom)) then
        Exit(I);
      Continue;
    end;
    if Layer is TScreenLayoutEllipseLayer then
    begin
      EllipseLayer := TScreenLayoutEllipseLayer(Layer);
      if PointInScreenLayoutEllipse(TPointF.Create(LogicalX, LogicalY),
        EllipseLayer.Bounds, EllipseLayer.RotationDegrees) then
        Exit(I);
      Continue;
    end;
    if Layer is TScreenLayoutEllipseArcShapeLayer then
    begin
      EllipseArcShape := TScreenLayoutEllipseArcShapeLayer(Layer);
      ShapePath := BuildScreenLayoutEllipseArcShapePath(EllipseArcShape);
      if ShapePath.Contains(LogicalX, LogicalY) then
        Exit(I);
      Continue;
    end;
    if Layer is TScreenLayoutArcLayer then
    begin
      ArcLayer := TScreenLayoutArcLayer(Layer);
      if ArcDistanceToPoint(ArcLayer, TPointF.Create(LogicalX, LogicalY)) <=
        Max(ArcLayer.StrokeWidth * 0.5, 6 / FZoom) then
        Exit(I);
      Continue;
    end;
    if Layer is TScreenLayoutRectangleLineLayer then
    begin
      RectangleLine := TScreenLayoutRectangleLineLayer(Layer);
      if (Layer is TScreenLayoutEllipseLineLayer) and
        (EllipseLineDistanceToPoint(TScreenLayoutEllipseLineLayer(Layer),
          TPointF.Create(LogicalX, LogicalY)) <=
          Max(RectangleLine.StrokeWidth * 0.5, 6 / FZoom)) then
        Exit(I);
      if Layer is TScreenLayoutEllipseLineLayer then
        Continue;
      if (Layer is TScreenLayoutRoundedRectangleLineLayer) and
        (RoundedRectangleLineDistanceToPoint(
          TScreenLayoutRoundedRectangleLineLayer(Layer),
          TPointF.Create(LogicalX, LogicalY)) <=
          Max(RectangleLine.StrokeWidth * 0.5, 6 / FZoom)) then
        Exit(I);
      if Layer is TScreenLayoutRoundedRectangleLineLayer then
        Continue;
      RectangleLineCorners := RectangleCorners(RectangleLine.Bounds,
        RectangleLine.RotationDegrees);
      for J := 0 to High(RectangleLineCorners) do
        if DistanceToSegment(TPointF.Create(LogicalX, LogicalY),
          RectangleLineCorners[J], RectangleLineCorners[(J + 1) mod 4]) <=
          Max(RectangleLine.StrokeWidth * 0.5, 6 / FZoom) then
          Exit(I);
      Continue;
    end;
    if Layer is TVectArtRectangleLayer then
    begin
      RectangleLayer := TVectArtRectangleLayer(Layer);
      if PointInRotatedRectangle(TPointF.Create(LogicalX, LogicalY),
        RectangleLayer.Bounds, RectangleLayer.RotationDegrees) then
        Exit(I);
    end;
  end;
end;

function TVectArtCanvasInteraction.NextLayerBehindAt(X, Y,
  CurrentIndex: Integer): Integer;
var
  HitIndex: Integer;
  SearchIndex: Integer;
begin
  Result := -1;
  if (FDocument = nil) or (FDocument.LayerCount <= 1) then
    Exit;
  SearchIndex := Min(CurrentIndex - 1, FDocument.LayerCount - 1);
  while SearchIndex >= 1 do
  begin
    HitIndex := HitTestLayer(X, Y, SearchIndex);
    if HitIndex < 1 then
      Break;
    if not FDocument[HitIndex].Locked then
      Exit(HitIndex);
    SearchIndex := HitIndex - 1;
  end;
  SearchIndex := FDocument.LayerCount - 1;
  while SearchIndex > CurrentIndex do
  begin
    HitIndex := HitTestLayer(X, Y, SearchIndex);
    if (HitIndex < 1) or (HitIndex <= CurrentIndex) then
      Break;
    if not FDocument[HitIndex].Locked then
      Exit(HitIndex);
    SearchIndex := HitIndex - 1;
  end;
  if (CurrentIndex > 0) and (CurrentIndex < FDocument.LayerCount) and
    FDocument[CurrentIndex].Visible and
    not FDocument[CurrentIndex].Locked then
    Result := CurrentIndex;
end;

function TVectArtCanvasInteraction.LayerAt(X, Y: Integer): Integer;
begin
  Result := HitTestLayer(X, Y);
end;

function TVectArtCanvasInteraction.LayersAt(X, Y: Integer): TArray<Integer>;
var
  HitIndex: Integer;
  SearchIndex: Integer;
begin
  Result := nil;
  if FDocument = nil then
    Exit;
  SearchIndex := FDocument.LayerCount - 1;
  while SearchIndex >= 1 do
  begin
    HitIndex := HitTestLayer(X, Y, SearchIndex);
    if HitIndex < 1 then
      Break;
    Result := Result + [HitIndex];
    SearchIndex := HitIndex - 1;
  end;
end;

function TVectArtCanvasInteraction.LayerScreenRect(Index: Integer): TRect;
var
  ArcLayer: TScreenLayoutArcLayer;
  Bounds: TRectF;
  ImageLayer: TVectArtImageLayer;
  PathLayer: TVectArtPathLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLayer: TVectArtRectangleLayer;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  Result := TRect.Empty;
  if (FDocument = nil) or (Index <= 0) or
    (Index >= FDocument.LayerCount) then
    Exit;
  if ((FDocument[Index] is TScreenLayoutGroupLayer) or not FDocument[Index].Transform.IsIdentity) and
    TryGetScreenLayoutLayerBounds(FDocument[Index], Bounds) then
  begin
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    Exit;
  end;
  if (FDocument[Index] is TScreenLayoutTextPathLayer) and
    TryGetScreenLayoutTextPathBounds(
      TScreenLayoutTextPathLayer(FDocument[Index]), Bounds) then
  begin
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    Exit;
  end;
  if
    not ((FDocument[Index] is TScreenLayoutRectangleLineLayer) or
      (FDocument[Index] is TVectArtRectangleLayer) or
      (FDocument[Index] is TScreenLayoutArcLayer) or
      (FDocument[Index] is TVectArtPathLayer) or
      (FDocument[Index] is TScreenLayoutShapeLayer) or
      (FDocument[Index] is TVectArtImageLayer)) then
    Exit;
  if FDocument[Index] is TVectArtImageLayer then
  begin
    ImageLayer := TVectArtImageLayer(FDocument[Index]);
    Bounds := ImagePointsBounds(ImageLayer.Points);
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    Exit;
  end;
  if FDocument[Index] is TVectArtPathLayer then
  begin
    PathLayer := TVectArtPathLayer(FDocument[Index]);
    Bounds := ScreenLayoutPathVerticesBounds(PathLayer.Vertices);
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    if Result.Width = 0 then
      Inc(Result.Right);
    if Result.Height = 0 then
      Inc(Result.Bottom);
    Exit;
  end;
  if FDocument[Index] is TScreenLayoutShapeLayer then
  begin
    ShapeLayer := TScreenLayoutShapeLayer(FDocument[Index]);
    Bounds := ScreenLayoutShapeContoursBounds(ShapeLayer.Contours);
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    if Result.Width = 0 then
      Inc(Result.Right);
    if Result.Height = 0 then
      Inc(Result.Bottom);
    Exit;
  end;
  if FDocument[Index] is TScreenLayoutRectangleLineLayer then
  begin
    RectangleLine := TScreenLayoutRectangleLineLayer(FDocument[Index]);
    Bounds := QuadBounds(RectangleCorners(RectangleLine.Bounds,
      RectangleLine.RotationDegrees));
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    Exit;
  end;
  if FDocument[Index] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[Index]);
    Bounds := ScreenLayoutEllipseBounds(ArcLayer.Bounds,
      ArcLayer.RotationDegrees);
    Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
      ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
    Exit;
  end;
  RectangleLayer := TVectArtRectangleLayer(FDocument[Index]);
  Bounds := QuadBounds(RectangleCorners(RectangleLayer.Bounds,
    RectangleLayer.RotationDegrees));
  Result := Rect(ToScreenX(Bounds.Left), ToScreenY(Bounds.Top),
    ToScreenX(Bounds.Right), ToScreenY(Bounds.Bottom));
end;

function TVectArtCanvasInteraction.SelectedLayersLogicalRect: TRectF;
var
  ArcLayer: TScreenLayoutArcLayer;
  Bounds: TRectF;
  Found: Boolean;
  I: Integer;
  ImageLayer: TVectArtImageLayer;
  PathLayer: TVectArtPathLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLayer: TVectArtRectangleLayer;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  Result := TRectF.Empty;
  Found := False;
  if FDocument = nil then
    Exit;
  for I := 1 to FDocument.LayerCount - 1 do
    if FDocument.IsLayerSelected(I) and FDocument[I].Visible and
      ((FDocument[I] is TScreenLayoutGroupLayer) or
       (FDocument[I] is TScreenLayoutRectangleLineLayer) or
       (FDocument[I] is TVectArtRectangleLayer) or
       (FDocument[I] is TScreenLayoutArcLayer) or
       (FDocument[I] is TVectArtPathLayer) or
       (FDocument[I] is TScreenLayoutShapeLayer) or
       (FDocument[I] is TVectArtImageLayer)) then
    begin
      if (FDocument[I] is TScreenLayoutGroupLayer) or not FDocument[I].Transform.IsIdentity then
      begin
        if not TryGetScreenLayoutLayerBounds(FDocument[I], Bounds) then
          Continue;
      end
      else if FDocument[I] is TScreenLayoutRectangleLineLayer then
      begin
        RectangleLine := TScreenLayoutRectangleLineLayer(FDocument[I]);
        Bounds := QuadBounds(RectangleCorners(RectangleLine.Bounds,
          RectangleLine.RotationDegrees));
      end
      else if FDocument[I] is TScreenLayoutTextPathLayer then
      begin
        if not TryGetScreenLayoutTextPathBounds(
          TScreenLayoutTextPathLayer(FDocument[I]), Bounds) then
          Continue;
      end
      else if FDocument[I] is TScreenLayoutArcLayer then
      begin
        ArcLayer := TScreenLayoutArcLayer(FDocument[I]);
        Bounds := ScreenLayoutEllipseBounds(ArcLayer.Bounds,
          ArcLayer.RotationDegrees);
      end
      else if FDocument[I] is TVectArtRectangleLayer then
      begin
        RectangleLayer := TVectArtRectangleLayer(FDocument[I]);
        Bounds := QuadBounds(RectangleCorners(RectangleLayer.Bounds,
          RectangleLayer.RotationDegrees));
      end
      else if FDocument[I] is TVectArtPathLayer then
      begin
        PathLayer := TVectArtPathLayer(FDocument[I]);
        Bounds := ScreenLayoutPathVerticesBounds(PathLayer.Vertices);
      end
      else if FDocument[I] is TScreenLayoutShapeLayer then
      begin
        ShapeLayer := TScreenLayoutShapeLayer(FDocument[I]);
        Bounds := ScreenLayoutShapeContoursBounds(ShapeLayer.Contours);
      end
      else
      begin
        ImageLayer := TVectArtImageLayer(FDocument[I]);
        Bounds := ImagePointsBounds(ImageLayer.Points);
      end;
      if not Found then
      begin
        Result := Bounds;
        Found := True;
      end
      else
      begin
        Result.Left := Min(Result.Left, Bounds.Left);
        Result.Top := Min(Result.Top, Bounds.Top);
        Result.Right := Max(Result.Right, Bounds.Right);
        Result.Bottom := Max(Result.Bottom, Bounds.Bottom);
      end;
    end;
end;

function TVectArtCanvasInteraction.SelectionContainsLockedLayer: Boolean;
var
  I: Integer;
begin
  Result := False;
  if FDocument = nil then
    Exit;
  for I := 1 to FDocument.LayerCount - 1 do
    if FDocument.IsLayerSelected(I) and FDocument[I].Locked then
      Exit(True);
end;

function TVectArtCanvasInteraction.SelectedLayersFrameOffset: Integer;
var
  ArcLayer: TScreenLayoutArcLayer;
  I: Integer;
  PathLayer: TVectArtPathLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  Result := SelectionFrameOffset(0, FZoom);
  if FDocument = nil then
    Exit;
  for I := 1 to FDocument.LayerCount - 1 do
    if FDocument.IsLayerSelected(I) and
      (FDocument[I] is TScreenLayoutRectangleLineLayer) then
    begin
      RectangleLine := TScreenLayoutRectangleLineLayer(FDocument[I]);
      Result := Max(Result, SelectionFrameOffset(RectangleLine.StrokeWidth,
        FZoom));
    end
    else if FDocument.IsLayerSelected(I) and
      (FDocument[I] is TScreenLayoutArcLayer) then
    begin
      ArcLayer := TScreenLayoutArcLayer(FDocument[I]);
      Result := Max(Result, SelectionFrameOffset(ArcLayer.StrokeWidth,
        FZoom));
    end
    else if FDocument.IsLayerSelected(I) and
      (FDocument[I] is TVectArtPathLayer) then
    begin
      PathLayer := TVectArtPathLayer(FDocument[I]);
      if not PathLayer.Closed then
        Result := Max(Result, SelectionFrameOffset(PathLayer.StrokeWidth,
          FZoom));
    end
    else if FDocument.IsLayerSelected(I) and
      (FDocument[I] is TScreenLayoutShapeLayer) then
    begin
      ShapeLayer := TScreenLayoutShapeLayer(FDocument[I]);
      Result := Max(Result, SelectionFrameOffset(ShapeLayer.StrokeWidth,
        FZoom));
    end;
end;

function TVectArtCanvasInteraction.SelectedLayerSelectionGeometry(
  out Geometry: TVectArtSelectionGeometry): Boolean;
var
  TransformQuad: TScreenLayoutQuad;
  ArcLayer: TScreenLayoutArcLayer;
  I: Integer;
  ImageLayer: TVectArtImageLayer;
  LogicalQuad: TVectArtQuad;
  PathLayer: TVectArtPathLayer;
  PathVertices: TArray<TScreenLayoutVertex>;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLayer: TVectArtRectangleLayer;
  ScreenQuad: TVectArtScreenQuad;
begin
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and (FDocument.SelectedIndex > 0) and
    not FDocument[FDocument.SelectedIndex].Transform.IsIdentity and
    TryGetScreenLayoutLayerQuad(FDocument[FDocument.SelectedIndex], TransformQuad) then
  begin
    for I := 0 to 3 do ScreenQuad[I] := Point(ToScreenX(TransformQuad[I].X),ToScreenY(TransformQuad[I].Y));
    Geometry := BuildRotatedSelectionGeometry(ScreenQuad,8); Exit(True);
  end;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextPathLayer) then
  begin
    Geometry := BuildSelectionGeometry(
      LayerScreenRect(FDocument.SelectedIndex),
      SelectionFrameOffset(0, FZoom));
    Geometry.Handles[vshTop] := TRect.Empty;
    Geometry.Handles[vshRight] := TRect.Empty;
    Geometry.Handles[vshBottom] := TRect.Empty;
    Geometry.Handles[vshLeft] := TRect.Empty;
    Exit(True);
  end;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is
      TScreenLayoutRectangleLineLayer) then
  begin
    RectangleLine := TScreenLayoutRectangleLineLayer(
      FDocument[FDocument.SelectedIndex]);
    LogicalQuad := RectangleCorners(RectangleLine.Bounds,
      RectangleLine.RotationDegrees);
    for I := 0 to High(ScreenQuad) do
      ScreenQuad[I] := Point(ToScreenX(LogicalQuad[I].X),
        ToScreenY(LogicalQuad[I].Y));
    Geometry := BuildRotatedSelectionGeometry(ScreenQuad,
      SelectionFrameOffset(RectangleLine.StrokeWidth, FZoom));
    Exit(True);
  end;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDocument.SelectedIndex]);
    LogicalQuad := RectangleCorners(ArcLayer.Bounds,
      ArcLayer.RotationDegrees);
    for I := 0 to High(ScreenQuad) do
      ScreenQuad[I] := Point(ToScreenX(LogicalQuad[I].X),
        ToScreenY(LogicalQuad[I].Y));
    Geometry := BuildRotatedSelectionGeometry(ScreenQuad,
      SelectionFrameOffset(ArcLayer.StrokeWidth, FZoom));
    Exit(True);
  end;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TVectArtImageLayer) then
  begin
    ImageLayer := TVectArtImageLayer(FDocument[FDocument.SelectedIndex]);
    for I := 0 to High(ScreenQuad) do
      ScreenQuad[I] := Point(ToScreenX(ImageLayer.Points[I].X),
        ToScreenY(ImageLayer.Points[I].Y));
    Geometry := BuildRotatedSelectionGeometry(ScreenQuad,
      SelectionFrameOffset(0, FZoom));
    Exit(True);
  end;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutShapeLayer) then
  begin
    Geometry := BuildPathSelectionGeometry(
      LayerScreenRect(FDocument.SelectedIndex),
      SelectedLayersFrameOffset);
    Exit(True);
  end;
  if (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) then
  begin
    PathLayer := TVectArtPathLayer(FDocument[FDocument.SelectedIndex]);
    PathVertices := PathLayer.Vertices;
    if not PathLayer.Closed and
      ScreenLayoutPathIsStraightLine(PathVertices) then
      Geometry := BuildLineSelectionGeometry(
        Point(ToScreenX(PathVertices[0].Position.X),
          ToScreenY(PathVertices[0].Position.Y)),
        Point(ToScreenX(PathVertices[1].Position.X),
          ToScreenY(PathVertices[1].Position.Y)))
    else
      Geometry := BuildPathSelectionGeometry(
        LayerScreenRect(FDocument.SelectedIndex),
        SelectionFrameOffset(0, FZoom));
    Exit(True);
  end;
  if FAxisAlignedSelection then
  begin
    Result := False;
    Exit;
  end;
  Result := (FDocument <> nil) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TVectArtRectangleLayer);
  if not Result then
    Exit;
  RectangleLayer := TVectArtRectangleLayer(
    FDocument[FDocument.SelectedIndex]);
  LogicalQuad := RectangleCorners(RectangleLayer.Bounds,
    RectangleLayer.RotationDegrees);
  for I := 0 to High(ScreenQuad) do
    ScreenQuad[I] := Point(ToScreenX(LogicalQuad[I].X),
      ToScreenY(LogicalQuad[I].Y));
  Geometry := BuildRotatedSelectionGeometry(ScreenQuad,
    SelectionFrameOffset(0, FZoom));
end;

function TVectArtCanvasInteraction.SelectedTextPathCharacterGeometry(
  out Geometry: TVectArtSelectionGeometry): Boolean;
begin
  Result := FTextPathCharacterInteraction.SelectedGeometry(Geometry);
end;

function TVectArtCanvasInteraction.SelectedLayersScreenRect: TRect;
var
  LogicalRect: TRectF;
begin
  Result := TRect.Empty;
  LogicalRect := SelectedLayersLogicalRect;
  if LogicalRect.IsEmpty then
    Exit;
  Result := Rect(ToScreenX(LogicalRect.Left), ToScreenY(LogicalRect.Top),
    ToScreenX(LogicalRect.Right), ToScreenY(LogicalRect.Bottom));
  if Result.Width = 0 then
    Inc(Result.Right);
  if Result.Height = 0 then
    Inc(Result.Bottom);
end;

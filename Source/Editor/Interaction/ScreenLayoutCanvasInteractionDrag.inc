// ドラッグ中の補正と変更の確定を担当し、操作開始時の状態をUndo履歴に引き継ぐ。
procedure TVectArtCanvasInteraction.CommitRotationCommand;
var
  ArcLayer: TScreenLayoutArcLayer;
  NewValue: Single;
  RectangleLine: TScreenLayoutRectangleLineLayer;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) then
    Exit;
  if FDocument[FDragLayerIndex] is TScreenLayoutRectangleLineLayer then
  begin
    RectangleLine := TScreenLayoutRectangleLineLayer(
      FDocument[FDragLayerIndex]);
    NewValue := RectangleLine.RotationDegrees;
  end
  else if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
    NewValue := ArcLayer.RotationDegrees;
  end
  else if FDocument[FDragLayerIndex] is TVectArtRectangleLayer then
    NewValue := TVectArtRectangleLayer(
      FDocument[FDragLayerIndex]).RotationDegrees
  else
    Exit;
  if not SameValue(FRotationStartValue, NewValue) then
    FEditHistory.AddApplied(TVectArtRotationCommand.Create(FDocument,
      FDragLayerIndex, FRotationStartValue, NewValue));
end;

procedure TVectArtCanvasInteraction.CommitTextPathRotationCommand;
var
  Command: TVectArtCompoundCommand;
  Layer: TScreenLayoutTextPathLayer;
  NewVertices: TArray<TScreenLayoutVertex>;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer) then
    Exit;
  Layer := TScreenLayoutTextPathLayer(FDocument[FDragLayerIndex]);
  NewVertices := Layer.EditablePathVertices;
  Command := TVectArtCompoundCommand.Create;
  if not SameValue(FRotationStartValue, Layer.RotationDegrees) then
    Command.Add(TVectArtRotationCommand.Create(FDocument,
      FDragLayerIndex, FRotationStartValue, Layer.RotationDegrees));
  if not ScreenLayoutPathVerticesEqual(FDragStartPathVertices,
    NewVertices) then
    Command.Add(TScreenLayoutPathVerticesCommand.Create(FDocument,
      FDragLayerIndex, FDragStartPathVertices, NewVertices));
  if Command.Count > 0 then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
end;

procedure TVectArtCanvasInteraction.CommitTextSpacingCommand;
var
  Command: TVectArtCompoundCommand;
  I: Integer;
  NewData: TScreenLayoutTextData;
  OldData: TScreenLayoutTextData;
begin
  if (FEditHistory = nil) or (FDocument = nil) then
    Exit;
  Command := TVectArtCompoundCommand.Create;
  for I := 0 to High(FTextSpacingLayerIndices) do
  begin
    if (FTextSpacingLayerIndices[I] <= 0) or
      (FTextSpacingLayerIndices[I] >= FDocument.LayerCount) or
      not (FDocument[FTextSpacingLayerIndices[I]] is
        TScreenLayoutTextLayer) then
      Continue;
    OldData := FTextSpacingStartData[I];
    NewData := CaptureScreenLayoutTextData(TScreenLayoutTextLayer(
      FDocument[FTextSpacingLayerIndices[I]]));
    if SameValue(OldData.LetterSpacingRatio,
        NewData.LetterSpacingRatio) and
      SameValue(OldData.LineSpacingRatio, NewData.LineSpacingRatio) and
      SameSingleArrays(OldData.IndividualLetterSpacingRatios,
        NewData.IndividualLetterSpacingRatios) and
      SameValue(OldData.Bounds.Left, NewData.Bounds.Left) and
      SameValue(OldData.Bounds.Top, NewData.Bounds.Top) and
      SameValue(OldData.Bounds.Right, NewData.Bounds.Right) and
      SameValue(OldData.Bounds.Bottom, NewData.Bounds.Bottom) then
      Continue;
    Command.Add(TScreenLayoutTextDataCommand.Create(FDocument,
      FTextSpacingLayerIndices[I], OldData, NewData));
  end;
  if Command.Count > 0 then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
end;

procedure TVectArtCanvasInteraction.CommitArcAnglesCommand;
var
  ArcLayer: TScreenLayoutArcLayer;
  NewStartAngle: Single;
  NewSweepAngle: Single;
  ShapeLayer: TScreenLayoutEllipseArcShapeLayer;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or
    not ((FDocument[FDragLayerIndex] is TScreenLayoutArcLayer) or
      (FDocument[FDragLayerIndex] is TScreenLayoutEllipseArcShapeLayer)) then
    Exit;
  if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
    NewStartAngle := ArcLayer.StartAngleDegrees;
    NewSweepAngle := ArcLayer.SweepAngleDegrees;
  end
  else
  begin
    ShapeLayer := TScreenLayoutEllipseArcShapeLayer(
      FDocument[FDragLayerIndex]);
    NewStartAngle := ShapeLayer.StartAngleDegrees;
    NewSweepAngle := ShapeLayer.SweepAngleDegrees;
  end;
  if not SameValue(FArcStartAngle, NewStartAngle) or
    not SameValue(FArcStartSweep, NewSweepAngle) then
    FEditHistory.AddApplied(TScreenLayoutArcAnglesCommand.Create(FDocument,
      FDragLayerIndex, FArcStartAngle, FArcStartSweep,
      NewStartAngle, NewSweepAngle));
end;

procedure TVectArtCanvasInteraction.CommitRoundedRadiusCommand;
var
  Bounds: TRectF;
  NewValue: TScreenLayoutCornerRadii;
  RotationDegrees: Single;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or not RoundedRectangleValues(
      FDocument[FDragLayerIndex], Bounds, NewValue, RotationDegrees) then
    Exit;
  if not SameValue(FRoundedRadiusStartValue.TopLeft, NewValue.TopLeft) or
    not SameValue(FRoundedRadiusStartValue.TopRight, NewValue.TopRight) or
    not SameValue(FRoundedRadiusStartValue.BottomRight,
      NewValue.BottomRight) or
    not SameValue(FRoundedRadiusStartValue.BottomLeft,
      NewValue.BottomLeft) then
    FEditHistory.AddApplied(TScreenLayoutRoundedRectangleRadiiCommand.Create(
      FDocument, FDragLayerIndex, FRoundedRadiusStartValue, NewValue));
end;

procedure TVectArtCanvasInteraction.CommitPathVerticesCommand;
var
  PathLayer: TVectArtPathLayer;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TVectArtPathLayer) then
    Exit;
  PathLayer := TVectArtPathLayer(FDocument[FDragLayerIndex]);
  if not ScreenLayoutPathVerticesEqual(FDragStartPathVertices,
    PathLayer.Vertices) then
    FEditHistory.AddApplied(TScreenLayoutPathVerticesCommand.Create(FDocument,
      FDragLayerIndex, FDragStartPathVertices, PathLayer.Vertices));
end;

procedure TVectArtCanvasInteraction.CommitShapeContoursCommand;
var
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TScreenLayoutShapeLayer) then
    Exit;
  ShapeLayer := TScreenLayoutShapeLayer(FDocument[FDragLayerIndex]);
  if not ScreenLayoutShapeContoursEqual(FDragStartShapeContours,
    ShapeLayer.Contours) then
    FEditHistory.AddApplied(TScreenLayoutShapeContoursCommand.Create(
      FDocument, FDragLayerIndex, FDragStartShapeContours,
      ShapeLayer.Contours));
end;

procedure TVectArtCanvasInteraction.CommitImagePointsCommand;
var
  I: Integer;
  ImageLayer: TVectArtImageLayer;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TVectArtImageLayer) then
    Exit;
  ImageLayer := TVectArtImageLayer(FDocument[FDragLayerIndex]);
  for I := 0 to High(FDragStartImagePoints) do
    if not SameValue(FDragStartImagePoints[I].X, ImageLayer.Points[I].X) or
      not SameValue(FDragStartImagePoints[I].Y, ImageLayer.Points[I].Y) then
    begin
      FEditHistory.AddApplied(TVectArtImagePointsCommand.Create(FDocument,
        FDragLayerIndex, FDragStartImagePoints, ImageLayer.Points));
      Exit;
    end;
end;

procedure TVectArtCanvasInteraction.ApplyImageResize(X, Y: Integer);
const
  MIDDLE_COORDINATE = 0.5;
var
  Anchor: TPointF;
  AnchorS: Single;
  AnchorT: Single;
  Delta: TPointF;
  DragPoint: TPointF;
  NewOrigin: TPointF;
  NewPoints: TVectArtImagePoints;
  NewU: TPointF;
  NewV: TPointF;
  S: Single;
  T: Single;
  U: TPointF;
  ULength: Single;
  UUnit: TPointF;
  V: TPointF;
  VLength: Single;
  VUnit: TPointF;
begin
  if (FDocument = nil) or (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TVectArtImageLayer) then
    Exit;
  case FDragHandle of
    vshTopLeft:     begin S := 0; T := 0; end;
    vshTop:         begin S := MIDDLE_COORDINATE; T := 0; end;
    vshTopRight:    begin S := 1; T := 0; end;
    vshRight:       begin S := 1; T := MIDDLE_COORDINATE; end;
    vshBottomRight: begin S := 1; T := 1; end;
    vshBottom:      begin S := MIDDLE_COORDINATE; T := 1; end;
    vshBottomLeft:  begin S := 0; T := 1; end;
    vshLeft:        begin S := 0; T := MIDDLE_COORDINATE; end;
  else
    Exit;
  end;
  U := TPointF.Create(FDragStartImagePoints[1].X -
    FDragStartImagePoints[0].X, FDragStartImagePoints[1].Y -
    FDragStartImagePoints[0].Y);
  V := TPointF.Create(FDragStartImagePoints[3].X -
    FDragStartImagePoints[0].X, FDragStartImagePoints[3].Y -
    FDragStartImagePoints[0].Y);
  ULength := Hypot(U.X, U.Y);
  VLength := Hypot(V.X, V.Y);
  if (ULength <= 0) or (VLength <= 0) then
    Exit;
  UUnit := TPointF.Create(U.X / ULength, U.Y / ULength);
  VUnit := TPointF.Create(V.X / VLength, V.Y / VLength);
  AnchorS := 1 - S;
  AnchorT := 1 - T;
  Anchor := TPointF.Create(FDragStartImagePoints[0].X + AnchorS * U.X +
    AnchorT * V.X, FDragStartImagePoints[0].Y + AnchorS * U.Y +
    AnchorT * V.Y);
  Delta := TPointF.Create((X - FDragStartMouse.X) / FZoom,
    (Y - FDragStartMouse.Y) / FZoom);
  DragPoint := TPointF.Create(FDragStartImagePoints[0].X + S * U.X +
    T * V.X + Delta.X, FDragStartImagePoints[0].Y + S * U.Y +
    T * V.Y + Delta.Y);
  if not SameValue(S, MIDDLE_COORDINATE) then
    ULength := ClampImageDimension(
      ((DragPoint.X - Anchor.X) * UUnit.X +
       (DragPoint.Y - Anchor.Y) * UUnit.Y) / (S - AnchorS), ULength);
  if not SameValue(T, MIDDLE_COORDINATE) then
    VLength := ClampImageDimension(
      ((DragPoint.X - Anchor.X) * VUnit.X +
       (DragPoint.Y - Anchor.Y) * VUnit.Y) / (T - AnchorT), VLength);
  NewU := TPointF.Create(UUnit.X * ULength, UUnit.Y * ULength);
  NewV := TPointF.Create(VUnit.X * VLength, VUnit.Y * VLength);
  NewOrigin := TPointF.Create(Anchor.X - AnchorS * NewU.X -
    AnchorT * NewV.X, Anchor.Y - AnchorS * NewU.Y - AnchorT * NewV.Y);
  NewPoints[0] := NewOrigin;
  NewPoints[1] := TPointF.Create(NewOrigin.X + NewU.X,
    NewOrigin.Y + NewU.Y);
  NewPoints[2] := TPointF.Create(NewOrigin.X + NewU.X + NewV.X,
    NewOrigin.Y + NewU.Y + NewV.Y);
  NewPoints[3] := TPointF.Create(NewOrigin.X + NewV.X,
    NewOrigin.Y + NewV.Y);
  FDocument.SetImagePoints(FDragLayerIndex, NewPoints);
end;

procedure TVectArtCanvasInteraction.AdjustVertexSnapPoint(
  Shift: TShiftState; var X, Y: Integer);
var
  CandidatePoints: TArray<TPointF>;
  LogicalPoint: TPointF;
  SnappedPoint: TPointF;
begin
  FSnapGuides := nil;
  if ssAlt in Shift then
    Exit;
  LogicalPoint := TPointF.Create(ToLogicalX(X), ToLogicalY(Y));
  if FDragMode = vcdmPathVertex then
    CandidatePoints := FPathInteraction.OtherDragVertexPositions
  else if FDragMode = vcdmShapeVertex then
    CandidatePoints := FShapeInteraction.OtherDragVertexPositions
  else
    CandidatePoints := nil;
  if SnapScreenLayoutPointWithCandidates(FDocument, LogicalPoint, FZoom,
    True, CandidatePoints, SnappedPoint, FSnapGuides) then
  begin
    X := ToScreenX(SnappedPoint.X);
    Y := ToScreenY(SnappedPoint.Y);
  end;
end;

function TVectArtCanvasInteraction.CanResetSelectedRotation: Boolean;
var
  Layer: TVectArtLayer;
begin
  Result := False;
  if (FDocument = nil) or (FDocument.SelectionCount <> 1) or
    (FDocument.SelectedIndex <= 0) then
    Exit;
  Layer := FDocument[FDocument.SelectedIndex];
  if Layer.Locked or not Layer.Transform.IsIdentity or (Layer is TScreenLayoutTextPathLayer) then
    Exit;
  Result := (Layer is TScreenLayoutRectangleLineLayer) or
    (Layer is TScreenLayoutArcLayer) or
    (Layer is TVectArtRectangleLayer);
end;

function TVectArtCanvasInteraction.ResetSelectedRotation: Boolean;
var
  ArcLayer: TScreenLayoutArcLayer;
  LayerIndex: Integer;
  OldValue: Single;
  RectangleLayer: TVectArtRectangleLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
begin
  Result := False;
  if not CanResetSelectedRotation then
    Exit;
  LayerIndex := FDocument.SelectedIndex;
  if FDocument[LayerIndex] is TScreenLayoutRectangleLineLayer then
  begin
    RectangleLine := TScreenLayoutRectangleLineLayer(FDocument[LayerIndex]);
    OldValue := RectangleLine.RotationDegrees;
    FDocument.SetRectangleLineRotation(LayerIndex, 0);
  end
  else if FDocument[LayerIndex] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[LayerIndex]);
    OldValue := ArcLayer.RotationDegrees;
    FDocument.SetArcRotation(LayerIndex, 0);
  end
  else
  begin
    RectangleLayer := TVectArtRectangleLayer(FDocument[LayerIndex]);
    OldValue := RectangleLayer.RotationDegrees;
    FDocument.SetRectangleRotation(LayerIndex, 0);
  end;
  if (FEditHistory <> nil) and not SameValue(OldValue, 0.0) then
    FEditHistory.AddApplied(TVectArtRotationCommand.Create(FDocument,
      LayerIndex, OldValue, 0));
  Result := True;
end;

procedure TVectArtCanvasInteraction.AdjustResizeSnapPoint(
  Shift: TShiftState; var X, Y: Integer);
var
  EnableX: Boolean;
  EnableY: Boolean;
  FilteredGuides: TArray<TScreenLayoutSnapGuide>;
  Guide: TScreenLayoutSnapGuide;
  ProposedBounds: TRectF;
  SourcePoint: TPointF;
  SnappedPoint: TPointF;
  TextLayer: TScreenLayoutTextLayer;
begin
  FSnapGuides := nil;
  if (ssAlt in Shift) or FDragIsImage then
    Exit;
  EnableX := FDragHandle in [vshTopLeft, vshTopRight, vshRight,
    vshBottomRight, vshBottomLeft, vshLeft];
  EnableY := FDragHandle in [vshTopLeft, vshTop, vshTopRight,
    vshBottomRight, vshBottom, vshBottomLeft];
  if not EnableX and not EnableY then
    Exit;
  if FDragIsTextPath then
    ProposedBounds := UniformResizedBounds(X, Y)
  else if FDragIsText and (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer) then
  begin
    TextLayer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
    if (ssShift in Shift) or
      (not (ssCtrl in Shift) and
       (TextLayer.TransformMode = slttmUniformScale)) then
      ProposedBounds := UniformResizedBounds(X, Y)
    else
      ProposedBounds := ResizedBounds(X, Y);
  end
  else
    ProposedBounds := ResizedBounds(X, Y);
  SourcePoint := ProposedBounds.CenterPoint;
  if FDragHandle in [vshTopLeft, vshLeft, vshBottomLeft] then
    SourcePoint.X := ProposedBounds.Left
  else if FDragHandle in [vshTopRight, vshRight, vshBottomRight] then
    SourcePoint.X := ProposedBounds.Right;
  if FDragHandle in [vshTopLeft, vshTop, vshTopRight] then
    SourcePoint.Y := ProposedBounds.Top
  else if FDragHandle in [vshBottomLeft, vshBottom, vshBottomRight] then
    SourcePoint.Y := ProposedBounds.Bottom;
  if not SnapScreenLayoutPoint(FDocument, SourcePoint, FZoom, True,
    SnappedPoint, FSnapGuides) then
    Exit;
  if EnableX then
    Inc(X, Round((SnappedPoint.X - SourcePoint.X) * FZoom));
  if EnableY then
    Inc(Y, Round((SnappedPoint.Y - SourcePoint.Y) * FZoom));
  FilteredGuides := nil;
  for Guide in FSnapGuides do
    if (EnableX and (Guide.Axis = slsaX)) or
      (EnableY and (Guide.Axis = slsaY)) then
      FilteredGuides := FilteredGuides + [Guide];
  FSnapGuides := FilteredGuides;
end;

procedure TVectArtCanvasInteraction.ApplyResizeSelection(
  Shift: TShiftState; X, Y: Integer);
var
  I: Integer;
  ImagePointIndex: Integer;
  NewBounds: TRectF;
  NewImagePoints: TVectArtImagePoints;
  NewPathVertices: TArray<TScreenLayoutVertex>;
  NewSelectionBounds: TRectF;
  NewShapeContours: TArray<TScreenLayoutContour>;
  ScaleX: Single;
  ScaleY: Single;
  StartBounds: TRectF;
  TextData: TScreenLayoutTextData;
  TextLayer: TScreenLayoutTextLayer;
begin
  if FDragIsTextPath and (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer) then
    NewSelectionBounds := UniformResizedBounds(X, Y)
  else if FDragIsText and (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer) then
  begin
    TextLayer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
    if ssCtrl in Shift then
      TextLayer.TransformMode := slttmFrameFit
    else if ssShift in Shift then
      TextLayer.TransformMode := slttmUniformScale;
    if TextLayer.TransformMode = slttmUniformScale then
      NewSelectionBounds := UniformResizedBounds(X, Y)
    else
      NewSelectionBounds := ResizedBounds(X, Y);
  end
  else
    NewSelectionBounds := ResizedBounds(X, Y);
  if FDragIsTextPath and (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer) then
  begin
    ScaleX := Abs(NewSelectionBounds.Width / FDragStartBounds.Width);
    ScaleY := Abs(NewSelectionBounds.Height / FDragStartBounds.Height);
    TextData := FTextResizeStartData;
    TextData.FontSize := Max(FTextResizeStartData.FontSize *
      Min(ScaleX, ScaleY), 1.0);
    FDocument.SetTextData(FDragLayerIndex, TextData);
    Exit;
  end;
  if FDragIsGroup and (FDragLayerIndex > 0) and
    (FDocument[FDragLayerIndex] is TScreenLayoutGroupLayer) then
  begin
    ScaleScreenLayoutLayer(FDocument[FDragLayerIndex],
      FDragCurrentGroupBounds, NewSelectionBounds);
    FDragCurrentGroupBounds := NewSelectionBounds;
    FDocument.Changed;
    Exit;
  end;
  ScaleX := NewSelectionBounds.Width / FDragStartBounds.Width;
  ScaleY := NewSelectionBounds.Height / FDragStartBounds.Height;
  for I := 0 to High(FMoveLayerIndices) do
  begin
    StartBounds := FMoveStartBounds[I];
    NewBounds.Left := NewSelectionBounds.Left +
      (StartBounds.Left - FDragStartBounds.Left) * ScaleX;
    NewBounds.Right := NewSelectionBounds.Left +
      (StartBounds.Right - FDragStartBounds.Left) * ScaleX;
    NewBounds.Top := NewSelectionBounds.Top +
      (StartBounds.Top - FDragStartBounds.Top) * ScaleY;
    NewBounds.Bottom := NewSelectionBounds.Top +
      (StartBounds.Bottom - FDragStartBounds.Top) * ScaleY;
    if FDocument[FMoveLayerIndices[I]] is TScreenLayoutRectangleLineLayer then
      FDocument.SetRectangleLineBounds(FMoveLayerIndices[I], NewBounds)
    else if FDocument[FMoveLayerIndices[I]] is TScreenLayoutArcLayer then
      FDocument.SetArcBounds(FMoveLayerIndices[I], NewBounds)
    else
      FDocument.SetRectangleBounds(FMoveLayerIndices[I], NewBounds);
  end;
  for I := 0 to High(FMoveImageLayerIndices) do
  begin
    for ImagePointIndex := 0 to High(NewImagePoints) do
      NewImagePoints[ImagePointIndex] := TPointF.Create(
        NewSelectionBounds.Left +
          (FMoveStartImagePoints[I][ImagePointIndex].X -
           FDragStartBounds.Left) * ScaleX,
        NewSelectionBounds.Top +
          (FMoveStartImagePoints[I][ImagePointIndex].Y -
           FDragStartBounds.Top) * ScaleY);
    FDocument.SetImagePoints(FMoveImageLayerIndices[I], NewImagePoints);
  end;
  if FDragIsPath then
  begin
    NewPathVertices := ScaleScreenLayoutPathVertices(
      FDragStartPathVertices, FDragStartBounds, NewSelectionBounds);
    FDocument.SetPathVertices(FDragLayerIndex, NewPathVertices);
  end;
  if FDragIsShape then
  begin
    NewShapeContours := ScaleScreenLayoutShapeContours(
      FDragStartShapeContours, FDragStartBounds, NewSelectionBounds);
    FDocument.SetShapeContours(FDragLayerIndex, NewShapeContours);
  end;
  for I := 0 to High(FMovePathLayerIndices) do
  begin
    NewPathVertices := ScaleScreenLayoutPathVertices(
      FMoveStartPathVertices[I], FDragStartBounds, NewSelectionBounds);
    FDocument.SetPathVertices(FMovePathLayerIndices[I], NewPathVertices);
  end;
  for I := 0 to High(FMoveShapeLayerIndices) do
  begin
    NewShapeContours := ScaleScreenLayoutShapeContours(
      FMoveStartShapeContours[I], FDragStartBounds, NewSelectionBounds);
    FDocument.SetShapeContours(FMoveShapeLayerIndices[I],
      NewShapeContours);
  end;
end;

procedure TVectArtCanvasInteraction.ApplyRangeSelection;
var
  I: Integer;
  Intersection: TRect;
  LayerRect: TRect;
  RangeRect: TRect;
  SelectedLayers: TList<Integer>;
begin
  if FDocument = nil then
    Exit;
  RangeRect := GetRangeSelectionRect;
  if (RangeRect.Width < 3) or (RangeRect.Height < 3) then
  begin
    FDocument.SetSelectedLayers([]);
    Exit;
  end;
  SelectedLayers := TList<Integer>.Create;
  try
    for I := 1 to FDocument.LayerCount - 1 do
      if FDocument[I].Visible and
        ((FDocument[I] is TScreenLayoutGroupLayer) or
         (FDocument[I] is TScreenLayoutRectangleLineLayer) or
         (FDocument[I] is TVectArtRectangleLayer) or
         (FDocument[I] is TScreenLayoutArcLayer) or
         (FDocument[I] is TVectArtPathLayer) or
         (FDocument[I] is TScreenLayoutShapeLayer) or
         (FDocument[I] is TVectArtImageLayer)) then
      begin
        LayerRect := LayerScreenRect(I);
        if IntersectRect(Intersection, RangeRect, LayerRect) then
          SelectedLayers.Add(I);
      end;
    FDocument.SetSelectedLayers(SelectedLayers.ToArray);
  finally
    SelectedLayers.Free;
  end;
end;

procedure TVectArtCanvasInteraction.CaptureMoveSelection;
var
  GroupIndex: Integer;
  I: Integer;
  ImageIndex: Integer;
  MoveIndex: Integer;
  PathIndex: Integer;
  ShapeIndex: Integer;
begin
  SetLength(FMoveLayerIndices, FDocument.SelectionCount);
  SetLength(FMoveStartBounds, FDocument.SelectionCount);
  SetLength(FMoveImageLayerIndices, FDocument.SelectionCount);
  SetLength(FMoveStartImagePoints, FDocument.SelectionCount);
  SetLength(FMovePathLayerIndices, FDocument.SelectionCount);
  SetLength(FMoveStartPathVertices, FDocument.SelectionCount);
  SetLength(FMoveShapeLayerIndices, FDocument.SelectionCount);
  SetLength(FMoveStartShapeContours, FDocument.SelectionCount);
  SetLength(FMoveGroupLayerIndices, FDocument.SelectionCount);
  MoveIndex := 0;
  ImageIndex := 0;
  PathIndex := 0;
  ShapeIndex := 0;
  GroupIndex := 0;
  FMoveGroupDX := 0;
  FMoveGroupDY := 0;
  for I := 1 to FDocument.LayerCount - 1 do
    if FDocument.IsLayerSelected(I) then
    begin
      if FDocument[I] is TScreenLayoutGroupLayer then
      begin
        FMoveGroupLayerIndices[GroupIndex] := I;
        Inc(GroupIndex);
      end
      else if (FDocument[I] is TScreenLayoutRectangleLineLayer) or
        (FDocument[I] is TVectArtRectangleLayer) or
        (FDocument[I] is TScreenLayoutArcLayer) then
      begin
        FMoveLayerIndices[MoveIndex] := I;
        if FDocument[I] is TScreenLayoutRectangleLineLayer then
          FMoveStartBounds[MoveIndex] :=
            TScreenLayoutRectangleLineLayer(FDocument[I]).Bounds
        else if FDocument[I] is TScreenLayoutArcLayer then
          FMoveStartBounds[MoveIndex] :=
            TScreenLayoutArcLayer(FDocument[I]).Bounds
        else
          FMoveStartBounds[MoveIndex] :=
            TVectArtRectangleLayer(FDocument[I]).Bounds;
        Inc(MoveIndex);
        if (FDragMode = vcdmMove) and
          FDocument[I].SupportsPathEditing then
        begin
          FMovePathLayerIndices[PathIndex] := I;
          FMoveStartPathVertices[PathIndex] :=
            FDocument[I].EditablePathVertices;
          Inc(PathIndex);
        end;
      end
      else if FDocument[I] is TVectArtImageLayer then
      begin
        FMoveImageLayerIndices[ImageIndex] := I;
        FMoveStartImagePoints[ImageIndex] :=
          TVectArtImageLayer(FDocument[I]).Points;
        Inc(ImageIndex);
      end
      else if FDocument[I] is TVectArtPathLayer then
      begin
        FMovePathLayerIndices[PathIndex] := I;
        FMoveStartPathVertices[PathIndex] :=
          TVectArtPathLayer(FDocument[I]).Vertices;
        Inc(PathIndex);
      end
      else if FDocument[I] is TScreenLayoutShapeLayer then
      begin
        FMoveShapeLayerIndices[ShapeIndex] := I;
        FMoveStartShapeContours[ShapeIndex] :=
          CloneScreenLayoutShapeContours(TScreenLayoutShapeLayer(
            FDocument[I]).Contours);
        Inc(ShapeIndex);
      end;
    end;
  SetLength(FMoveLayerIndices, MoveIndex);
  SetLength(FMoveStartBounds, MoveIndex);
  SetLength(FMoveImageLayerIndices, ImageIndex);
  SetLength(FMoveStartImagePoints, ImageIndex);
  SetLength(FMovePathLayerIndices, PathIndex);
  SetLength(FMoveStartPathVertices, PathIndex);
  SetLength(FMoveShapeLayerIndices, ShapeIndex);
  SetLength(FMoveStartShapeContours, ShapeIndex);
  SetLength(FMoveGroupLayerIndices, GroupIndex);
end;

procedure TVectArtCanvasInteraction.CommitBoundsCommand;
var
  BoundsChanged: Boolean;
  Command: TVectArtCompoundCommand;
  I: Integer;
  ImageChanged: Boolean;
  ImageLayer: TVectArtImageLayer;
  ImagePointIndex: Integer;
  NewBounds: TArray<TRectF>;
  PathLayer: TVectArtLayer;
  ShapeLayer: TScreenLayoutShapeLayer;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    ((Length(FMoveLayerIndices) = 0) and
     (Length(FMoveImageLayerIndices) = 0) and
     (Length(FMovePathLayerIndices) = 0) and
     (Length(FMoveShapeLayerIndices) = 0) and
     (Length(FMoveGroupLayerIndices) = 0)) then
    Exit;
  Command := TVectArtCompoundCommand.Create;
  SetLength(NewBounds, Length(FMoveLayerIndices));
  BoundsChanged := False;
  for I := 0 to High(FMoveLayerIndices) do
  begin
    if FDocument[FMoveLayerIndices[I]] is TScreenLayoutRectangleLineLayer then
      NewBounds[I] := TScreenLayoutRectangleLineLayer(
        FDocument[FMoveLayerIndices[I]]).Bounds
    else if FDocument[FMoveLayerIndices[I]] is TScreenLayoutArcLayer then
      NewBounds[I] := TScreenLayoutArcLayer(
        FDocument[FMoveLayerIndices[I]]).Bounds
    else
      NewBounds[I] := TVectArtRectangleLayer(
        FDocument[FMoveLayerIndices[I]]).Bounds;
    BoundsChanged := BoundsChanged or
      not SameValue(NewBounds[I].Left, FMoveStartBounds[I].Left) or
      not SameValue(NewBounds[I].Top, FMoveStartBounds[I].Top) or
      not SameValue(NewBounds[I].Right, FMoveStartBounds[I].Right) or
      not SameValue(NewBounds[I].Bottom, FMoveStartBounds[I].Bottom);
  end;
  if BoundsChanged then
    Command.Add(TVectArtBoundsCommand.Create(FDocument,
      FMoveLayerIndices, FMoveStartBounds, NewBounds));
  for I := 0 to High(FMoveImageLayerIndices) do
  begin
    ImageLayer := TVectArtImageLayer(FDocument[FMoveImageLayerIndices[I]]);
    ImageChanged := False;
    for ImagePointIndex := 0 to High(ImageLayer.Points) do
      ImageChanged := ImageChanged or
        not SameValue(FMoveStartImagePoints[I][ImagePointIndex].X,
          ImageLayer.Points[ImagePointIndex].X) or
        not SameValue(FMoveStartImagePoints[I][ImagePointIndex].Y,
          ImageLayer.Points[ImagePointIndex].Y);
    if ImageChanged then
      Command.Add(TVectArtImagePointsCommand.Create(FDocument,
        FMoveImageLayerIndices[I], FMoveStartImagePoints[I],
      ImageLayer.Points));
  end;
  for I := 0 to High(FMovePathLayerIndices) do
  begin
    PathLayer := FDocument[FMovePathLayerIndices[I]];
    if not ScreenLayoutPathVerticesEqual(FMoveStartPathVertices[I],
      PathLayer.EditablePathVertices) then
      Command.Add(TScreenLayoutPathVerticesCommand.Create(FDocument,
        FMovePathLayerIndices[I], FMoveStartPathVertices[I],
        PathLayer.EditablePathVertices));
  end;
  for I := 0 to High(FMoveShapeLayerIndices) do
  begin
    ShapeLayer := TScreenLayoutShapeLayer(
      FDocument[FMoveShapeLayerIndices[I]]);
    if not ScreenLayoutShapeContoursEqual(FMoveStartShapeContours[I],
      ShapeLayer.Contours) then
      Command.Add(TScreenLayoutShapeContoursCommand.Create(FDocument,
        FMoveShapeLayerIndices[I], FMoveStartShapeContours[I],
        ShapeLayer.Contours));
  end;
  if (Length(FMoveGroupLayerIndices) > 0) and
    (not SameValue(FMoveGroupDX, 0.0) or
     not SameValue(FMoveGroupDY, 0.0)) then
    Command.Add(TScreenLayoutTranslateGroupsCommand.Create(FDocument,
      FMoveGroupLayerIndices, FMoveGroupDX, FMoveGroupDY));
  if Command.Count > 0 then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
end;

procedure TVectArtCanvasInteraction.CommitTextResizeCommand;
var
  NewData: TScreenLayoutTextData;
begin
  if (FEditHistory = nil) or (FDocument = nil) or
    (FDragLayerIndex <= 0) or
    not (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer) then
    Exit;
  NewData := CaptureScreenLayoutTextData(
    TScreenLayoutTextLayer(FDocument[FDragLayerIndex]));
  if SameValue(FTextResizeStartData.Bounds.Left, NewData.Bounds.Left) and
    SameValue(FTextResizeStartData.Bounds.Top, NewData.Bounds.Top) and
    SameValue(FTextResizeStartData.Bounds.Right, NewData.Bounds.Right) and
    SameValue(FTextResizeStartData.Bounds.Bottom, NewData.Bounds.Bottom) and
    SameValue(FTextResizeStartData.FontSize, NewData.FontSize) and
    (FTextResizeStartData.TransformMode = NewData.TransformMode) then
    Exit;
  FEditHistory.AddApplied(TScreenLayoutTextDataCommand.Create(FDocument,
    FDragLayerIndex, FTextResizeStartData, NewData));
end;

procedure TVectArtCanvasInteraction.EndDrag;
begin
  if FDeferredMoveNotification then
  begin
    FDeferredMoveNotification := False;
    if FDocument <> nil then
      FDocument.EndDeferredNotification;
  end;
  FDragMode := vcdmNone;
  FDragHandle := vshNone;
  FDragLayerIndex := -1;
  FTextPathCharacterClickCandidate := -1;
  FTextPathCharacterInteraction.EndDrag;
  FPathInteraction.EndDrag;
  FShapeInteraction.EndDrag;
  FDragIsImage := False;
  FDragIsGroup := False;
  FDragIsPath := False;
  FDragIsShape := False;
  FDragIsText := False;
  FDragIsTextPath := False;
  FMoveOccurred := False;
  FRotationSnapped := False;
  FToggleSelectionModeOnClick := False;
  FClickTopLayerIndex := -1;
  FSelectBehindOnClick := False;
  FSnapGuides := nil;
  SetLength(FMoveLayerIndices, 0);
  SetLength(FMoveStartBounds, 0);
  SetLength(FMoveImageLayerIndices, 0);
  SetLength(FMoveStartImagePoints, 0);
  SetLength(FMovePathLayerIndices, 0);
  SetLength(FMoveStartPathVertices, 0);
  SetLength(FMoveShapeLayerIndices, 0);
  SetLength(FMoveStartShapeContours, 0);
  SetLength(FMoveGroupLayerIndices, 0);
  FMoveGroupDX := 0;
  FMoveGroupDY := 0;
  FGroupRotationDegrees := 0;
  SetLength(FDragStartPathVertices, 0);
  SetLength(FDragStartShapeContours, 0);
  SetLength(FTextSpacingLayerIndices, 0);
  SetLength(FTextSpacingStartData, 0);
  FTextSpacingGapIndex := -1;
end;

// 押下から解放までのマウス入力を同じドラッグ状態で管理し、編集モードごとの処理へ渡す。
function TVectArtCanvasInteraction.MouseDown(Button: TMouseButton;
  X, Y: Integer): Boolean;
begin
  Result := MouseDown(Button, [], X, Y);
end;

function TVectArtCanvasInteraction.MouseDown(Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer): Boolean;
var
  ArcHandles: TScreenLayoutArcAngleHandles;
  ArcLayer: TScreenLayoutArcLayer;
  ArcShapeLayer: TScreenLayoutEllipseArcShapeLayer;
  CenterX: Single;
  CenterY: Single;
  CharacterDragMode: TScreenLayoutTextPathCharacterDragMode;
  CornerHandle: TScreenLayoutRoundedCornerHandle;
  CornerHandles: TArray<TScreenLayoutRoundedCornerHandle>;
  CtrlTextResize: Boolean;
  Geometry: TVectArtSelectionGeometry;
  ImageBounds: TRectF;
  ImageLayer: TVectArtImageLayer;
  PathBounds: TRectF;
  PathLayer: TVectArtPathLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLayer: TVectArtRectangleLayer;
  RadiusHandleRect: TRect;
  RoundedBounds: TRectF;
  RoundedRotation: Single;
  SelectionRect: TRect;
  ShapeBounds: TRectF;
  ShapeLayer: TScreenLayoutShapeLayer;
  TextLayer: TScreenLayoutTextLayer;
  TextData: TScreenLayoutTextData;
  TextIndividualHandles: TArray<TScreenLayoutTextIndividualSpacingHandle>;
  TextSelection: TArray<Integer>;
  TextSpacingHandles: TScreenLayoutTextSpacingHandles;
  I: Integer;
  ProtectSelection: Boolean;
  SelectedHitLayerIndex: Integer;
  TopHitLayerIndex: Integer;
  VertexCaptureNeeded: Boolean;
  WasSelected: Boolean;
begin
  Result := False;
  if (FDocument = nil) or (FZoom <= 0) then
    Exit;
  if MouseDownSelectedVertex(Button, Shift, X, Y,
    VertexCaptureNeeded) then
  begin
    // 右クリックの頂点削除はキャプチャ不要だが、Canvas側には処理済みと返して
    // 背景パンの開始を抑止する。
    if Button = mbRight then
      Exit(True);
    Exit(VertexCaptureNeeded);
  end;
  if Button = mbRight then
    Exit(False);
  if Button <> mbLeft then
    Exit;
  FClickTopLayerIndex := -1;
  FSelectBehindOnClick := False;
  CtrlTextResize := False;
  if (ssCtrl in Shift) and (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextLayer) and
    not FDocument[FDocument.SelectedIndex].Locked then
  begin
    SelectionRect := SelectedLayersScreenRect;
    if not SelectionRect.IsEmpty then
    begin
      if not SelectedLayerSelectionGeometry(Geometry) then
        Geometry := BuildSelectionGeometry(SelectionRect,
          SelectedLayersFrameOffset);
      CtrlTextResize := HitTestSelectionHandle(Point(X, Y), Geometry) <>
        vshNone;
    end;
  end;
  if (ssCtrl in Shift) and not CtrlTextResize then
  begin
    FDragLayerIndex := HitTestLayer(X, Y);
    if FDragLayerIndex > 0 then
      FDocument.ToggleSelectedLayer(FDragLayerIndex);
    FDragLayerIndex := -1;
    // 選択だけでドラッグは開始しないため、Canvasへマウスキャプチャを要求しない。
    Exit(False);
  end;
  FPathInteraction.ClearSelection;
  FShapeInteraction.ClearSelection;
  TextIndividualHandles := SelectedTextIndividualSpacingHandlesCore;
  for I := 0 to High(TextIndividualHandles) do
    if PtInRect(TextIndividualHandles[I].HitRect, Point(X, Y)) then
    begin
      FDragMode := vcdmTextIndividualLetterSpacing;
      FTextSpacingGapIndex := TextIndividualHandles[I].GapIndex;
      SetLength(FTextSpacingLayerIndices, 1);
      SetLength(FTextSpacingStartData, 1);
      FTextSpacingLayerIndices[0] := FDocument.SelectedIndex;
      FTextSpacingStartData[0] := CaptureScreenLayoutTextData(
        TScreenLayoutTextLayer(FDocument[FDocument.SelectedIndex]));
      FDragLayerIndex := FDocument.SelectedIndex;
      TextLayer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
      FTextSpacingRotation := TextLayer.RotationDegrees;
      FTextSpacingFontSize := Max(TextLayer.FontSize, 1.0);
      FTextSpacingCenter := TextLayer.Bounds.CenterPoint;
      FDragStartMouse := Point(X, Y);
      if ssDouble in Shift then
      begin
        TextData := FTextSpacingStartData[0];
        TextData.IndividualLetterSpacingRatios :=
          Copy(FTextSpacingStartData[0].IndividualLetterSpacingRatios);
        if FTextSpacingGapIndex <
          Length(TextData.IndividualLetterSpacingRatios) then
          TextData.IndividualLetterSpacingRatios[
            FTextSpacingGapIndex] := 0;
        FDocument.SetTextData(FDragLayerIndex, TextData);
        CommitTextSpacingCommand;
        EndDrag;
        Exit(False);
      end;
      Exit(True);
    end;
  if SelectedTextSpacingHandlesCore(TextSpacingHandles) then
  begin
    if PointHitsTextSpacingArrow(Point(X, Y),
      TextSpacingHandles.LetterLineStart,
      TextSpacingHandles.LetterLineEnd) then
      FDragMode := vcdmTextLetterSpacing
    else if TextSpacingHandles.HasLineSpacing and
      PointHitsTextSpacingArrow(Point(X, Y),
        TextSpacingHandles.LineLineStart,
        TextSpacingHandles.LineLineEnd) then
      FDragMode := vcdmTextLineSpacing;
    if FDragMode in [vcdmTextLetterSpacing, vcdmTextLineSpacing,
      vcdmTextIndividualLetterSpacing] then
    begin
      TextSelection := FDocument.GetSelectedLayerIndices;
      SetLength(FTextSpacingLayerIndices, Length(TextSelection));
      SetLength(FTextSpacingStartData, Length(TextSelection));
      for I := 0 to High(TextSelection) do
      begin
        FTextSpacingLayerIndices[I] := TextSelection[I];
        FTextSpacingStartData[I] := CaptureScreenLayoutTextData(
          TScreenLayoutTextLayer(FDocument[TextSelection[I]]));
      end;
      FDragLayerIndex := FDocument.SelectedIndex;
      TextLayer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
      FTextSpacingRotation := TextLayer.RotationDegrees;
      FTextSpacingFontSize := Max(TextLayer.FontSize, 1.0);
      FTextSpacingCenter := TextLayer.Bounds.CenterPoint;
      FDragStartMouse := Point(X, Y);
      if ssDouble in Shift then
      begin
        FDocument.BeginUpdate;
        try
          for I := 0 to High(FTextSpacingLayerIndices) do
          begin
            TextData := FTextSpacingStartData[I];
            if FDragMode = vcdmTextLetterSpacing then
              TextData.LetterSpacingRatio := 0
            else
              TextData.LineSpacingRatio := 0;
            FDocument.SetTextData(FTextSpacingLayerIndices[I], TextData);
          end;
        finally
          FDocument.EndUpdate;
        end;
        CommitTextSpacingCommand;
        EndDrag;
        Exit(False);
      end;
      Exit(True);
    end;
  end;
  if not SelectionContainsLockedLayer and
    SelectedArcAngleHandlesCore(ArcHandles) then
  begin
    if PtInRect(ArcHandles.StartHandle, Point(X, Y)) then
      FDragMode := vcdmArcStartAngle
    else if PtInRect(ArcHandles.EndHandle, Point(X, Y)) then
      FDragMode := vcdmArcEndAngle;
    if FDragMode in [vcdmArcStartAngle, vcdmArcEndAngle] then
    begin
      FDragLayerIndex := FDocument.SelectedIndex;
      if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
      begin
        ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
        FArcStartAngle := ArcLayer.StartAngleDegrees;
        FArcStartSweep := ArcLayer.SweepAngleDegrees;
      end
      else
      begin
        ArcShapeLayer := TScreenLayoutEllipseArcShapeLayer(
          FDocument[FDragLayerIndex]);
        FArcStartAngle := ArcShapeLayer.StartAngleDegrees;
        FArcStartSweep := ArcShapeLayer.SweepAngleDegrees;
      end;
      FDragStartMouse := Point(X, Y);
      Exit(True);
    end;
  end;
  if not SelectionContainsLockedLayer and
    SelectedRoundedRectangleRadiusHandle(RadiusHandleRect) and
    PtInRect(RadiusHandleRect, Point(X, Y)) then
  begin
    FSelectedRoundedCorner := slrcNone;
    FDragMode := vcdmRoundedRadius;
    FDragLayerIndex := FDocument.SelectedIndex;
    RoundedRectangleValues(FDocument[FDragLayerIndex], RoundedBounds,
      FRoundedRadiusStartValue, RoundedRotation);
    FDragStartMouse := Point(X, Y);
    Exit(True);
  end;
  CornerHandles := SelectedRoundedRectangleCornerHandles;
  for CornerHandle in CornerHandles do
    if not SelectionContainsLockedLayer and
      PtInRect(CornerHandle.Bounds, Point(X, Y)) then
    begin
      FSelectedRoundedCorner := CornerHandle.Corner;
      FDragMode := vcdmRoundedCornerRadius;
      FDragLayerIndex := FDocument.SelectedIndex;
      RoundedRectangleValues(FDocument[FDragLayerIndex], RoundedBounds,
        FRoundedRadiusStartValue, RoundedRotation);
      FDragStartMouse := Point(X, Y);
      Exit(True);
    end;
  FSelectedRoundedCorner := slrcNone;
  if not SelectionContainsLockedLayer then
  begin
    CharacterDragMode := FTextPathCharacterInteraction.BeginDragAt(X, Y);
    if CharacterDragMode <> sltpcdmNone then
    begin
      FDragLayerIndex := FDocument.SelectedIndex;
      FDragStartMouse := Point(X, Y);
      if CharacterDragMode = sltpcdmMove then
        FDragMode := vcdmTextPathCharacterMove
      else
      begin
        FDragMode := vcdmTextPathCharacterResize;
        FDragHandle := FTextPathCharacterInteraction.DragHandle;
      end;
      Exit(True);
    end;
  end;
  SelectionRect := SelectedLayersScreenRect;
  if not SelectionRect.IsEmpty and not SelectionContainsLockedLayer then
  begin
    if not SelectedLayerSelectionGeometry(Geometry) then
      Geometry := BuildSelectionGeometry(SelectionRect,
        SelectedLayersFrameOffset);
    if not FAxisAlignedSelection and (FDocument.SelectionCount = 1) and
      HitTestRotationHandle(Point(X, Y), Geometry) and
      ((FDocument[FDocument.SelectedIndex] is TScreenLayoutGroupLayer) or
       (FDocument[FDocument.SelectedIndex] is TScreenLayoutRectangleLineLayer) or
       (FDocument[FDocument.SelectedIndex] is TVectArtRectangleLayer) or
       (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) or
       (FDocument[FDocument.SelectedIndex] is TVectArtImageLayer) or
       (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) or
       (FDocument[FDocument.SelectedIndex] is TScreenLayoutShapeLayer)) then
    begin
      if (ssDouble in Shift) and ResetSelectedRotation then
        Exit(False);
      FRotationSnapped := False;
      FDragMode := vcdmRotate;
      FDragLayerIndex := FDocument.SelectedIndex;
      FDragIsGroup := FDocument[FDragLayerIndex] is TScreenLayoutGroupLayer;
      FDragIsImage := FDocument[FDragLayerIndex] is TVectArtImageLayer;
      FDragIsPath := FDocument[FDragLayerIndex] is TVectArtPathLayer;
      FDragIsShape := FDocument[FDragLayerIndex] is
        TScreenLayoutShapeLayer;
      FDragIsTextPath := FDocument[FDragLayerIndex] is
        TScreenLayoutTextPathLayer;
      if FDragIsGroup then
      begin
        if not TryGetScreenLayoutLayerBounds(
          FDocument[FDragLayerIndex], FDragStartBounds) then
          Exit(False);
        FDragCurrentGroupBounds := FDragStartBounds;
        FGroupRotationCenter := FDragStartBounds.CenterPoint;
        FGroupRotationDegrees := 0;
        FRotationStartValue := 0;
        CenterX := ToScreenX(FGroupRotationCenter.X);
        CenterY := ToScreenY(FGroupRotationCenter.Y);
      end
      else if FDragIsImage then
      begin
        ImageLayer := TVectArtImageLayer(FDocument[FDragLayerIndex]);
        FDragStartImagePoints := ImageLayer.Points;
        ImageBounds := ImagePointsBounds(ImageLayer.Points);
        FRotationStartValue := 0;
        CenterX := ToScreenX((ImageBounds.Left + ImageBounds.Right) * 0.5);
        CenterY := ToScreenY((ImageBounds.Top + ImageBounds.Bottom) * 0.5);
      end
      else if FDragIsPath then
      begin
        PathLayer := TVectArtPathLayer(FDocument[FDragLayerIndex]);
        FDragStartPathVertices := PathLayer.Vertices;
        PathBounds := ScreenLayoutPathVerticesBounds(
          FDragStartPathVertices);
        FRotationStartValue := 0;
        CenterX := ToScreenX((PathBounds.Left + PathBounds.Right) * 0.5);
        CenterY := ToScreenY((PathBounds.Top + PathBounds.Bottom) * 0.5);
      end
      else if FDragIsShape then
      begin
        ShapeLayer := TScreenLayoutShapeLayer(FDocument[FDragLayerIndex]);
        FDragStartShapeContours := CloneScreenLayoutShapeContours(
          ShapeLayer.Contours);
        ShapeBounds := ScreenLayoutShapeContoursBounds(
          FDragStartShapeContours);
        FRotationStartValue := 0;
        CenterX := ToScreenX((ShapeBounds.Left + ShapeBounds.Right) * 0.5);
        CenterY := ToScreenY((ShapeBounds.Top + ShapeBounds.Bottom) * 0.5);
      end
      else if FDragIsTextPath then
      begin
        TextLayer := TScreenLayoutTextLayer(FDocument[FDragLayerIndex]);
        if not TryGetScreenLayoutTextPathBounds(
          TScreenLayoutTextPathLayer(TextLayer), FDragStartBounds) then
          FDragStartBounds := TextLayer.Bounds;
        FDragStartPathVertices :=
          FDocument[FDragLayerIndex].EditablePathVertices;
        FRotationStartValue := TextLayer.RotationDegrees;
        CenterX := ToScreenX(FDragStartBounds.CenterPoint.X);
        CenterY := ToScreenY(FDragStartBounds.CenterPoint.Y);
      end
      else
      begin
        if FDocument[FDragLayerIndex] is TScreenLayoutRectangleLineLayer then
        begin
          RectangleLine := TScreenLayoutRectangleLineLayer(
            FDocument[FDragLayerIndex]);
          FRotationStartValue := RectangleLine.RotationDegrees;
          CenterX := ToScreenX((RectangleLine.Bounds.Left +
            RectangleLine.Bounds.Right) * 0.5);
          CenterY := ToScreenY((RectangleLine.Bounds.Top +
            RectangleLine.Bounds.Bottom) * 0.5);
        end
        else if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
        begin
          ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
          FRotationStartValue := ArcLayer.RotationDegrees;
          CenterX := ToScreenX((ArcLayer.Bounds.Left +
            ArcLayer.Bounds.Right) * 0.5);
          CenterY := ToScreenY((ArcLayer.Bounds.Top +
            ArcLayer.Bounds.Bottom) * 0.5);
        end
        else
        begin
          RectangleLayer := TVectArtRectangleLayer(
            FDocument[FDragLayerIndex]);
          FRotationStartValue := RectangleLayer.RotationDegrees;
          CenterX := ToScreenX((RectangleLayer.Bounds.Left +
            RectangleLayer.Bounds.Right) * 0.5);
          CenterY := ToScreenY((RectangleLayer.Bounds.Top +
            RectangleLayer.Bounds.Bottom) * 0.5);
        end;
      end;
      FRotationStartMouseAngle := RadToDeg(ArcTan2(Y - CenterY,
        X - CenterX));
    end
    else
    begin
      FDragHandle := HitTestSelectionHandle(Point(X, Y), Geometry);
      if FDragHandle <> vshNone then
      begin
        FDragMode := vcdmResize;
        FDragLayerIndex := FDocument.SelectedIndex;
        FDragIsGroup := (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TScreenLayoutGroupLayer);
        FDragIsImage := (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TVectArtImageLayer);
        FDragIsPath := (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TVectArtPathLayer);
        FDragIsShape := (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TScreenLayoutShapeLayer);
        FDragIsText := (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TScreenLayoutTextLayer);
        FDragIsTextPath := FDragIsText and
          (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer);
        if FDragIsText then
          FTextResizeStartData := CaptureScreenLayoutTextData(
            TScreenLayoutTextLayer(FDocument[FDragLayerIndex]));
        if FDragIsGroup then
        begin
          if not TryGetScreenLayoutLayerBounds(
            FDocument[FDragLayerIndex], FDragStartBounds) then
            Exit(False);
          FDragCurrentGroupBounds := FDragStartBounds;
        end
        else if FDragIsImage then
          FDragStartImagePoints := TVectArtImageLayer(
            FDocument[FDragLayerIndex]).Points
        else if FDragIsPath then
          FDragStartPathVertices := TVectArtPathLayer(
            FDocument[FDragLayerIndex]).Vertices
        else if FDragIsShape then
          FDragStartShapeContours := CloneScreenLayoutShapeContours(
            TScreenLayoutShapeLayer(
              FDocument[FDragLayerIndex]).Contours)
        else if not FDragIsGroup then
          CaptureMoveSelection;
        if (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TScreenLayoutRectangleLineLayer) then
          FDragStartBounds := TScreenLayoutRectangleLineLayer(
            FDocument[FDragLayerIndex]).Bounds
        else if (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer) then
        begin
          if not TryGetScreenLayoutTextPathBounds(
            TScreenLayoutTextPathLayer(FDocument[FDragLayerIndex]),
            FDragStartBounds) then
            FDragStartBounds := TScreenLayoutTextPathLayer(
              FDocument[FDragLayerIndex]).Bounds;
        end
        else if (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TScreenLayoutArcLayer) then
          FDragStartBounds := TScreenLayoutArcLayer(
            FDocument[FDragLayerIndex]).Bounds
        else if (FDocument.SelectionCount = 1) and
          (FDocument[FDragLayerIndex] is TVectArtRectangleLayer) then
          FDragStartBounds := TVectArtRectangleLayer(
            FDocument[FDragLayerIndex]).Bounds
        else if not FDragIsGroup then
          FDragStartBounds := SelectedLayersLogicalRect;
      end;
    end;
  end;
  if FDragMode = vcdmNone then
  begin
    TopHitLayerIndex := HitTestLayer(X, Y);
    SelectedHitLayerIndex := HitTestLayer(X, Y, -1, True);
    ProtectSelection := (SelectedHitLayerIndex > 0) and
      not SelectionContainsLockedLayer and
      not FDocument[SelectedHitLayerIndex].Locked;
    if ProtectSelection then
      FDragLayerIndex := SelectedHitLayerIndex
    else
      FDragLayerIndex := TopHitLayerIndex;
    FClickTopLayerIndex := TopHitLayerIndex;
    FSelectBehindOnClick := ssAlt in Shift;
    if FDragLayerIndex < 0 then
    begin
      FDocument.SelectedIndex := -1;
      if not PtInRect(FCanvasBounds, Point(X, Y)) then
        Exit;
      FDragMode := vcdmRangeSelect;
      FRangeStart := Point(X, Y);
      FRangeCurrent := FRangeStart;
      Exit(True);
    end
    else
    begin
      WasSelected := FDocument.IsLayerSelected(FDragLayerIndex);
      FTextPathCharacterClickCandidate := -1;
      if WasSelected and (FDocument.SelectionCount = 1) and
        (FDocument.SelectedIndex = FDragLayerIndex) and
        (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer) then
        FTextPathCharacterClickCandidate :=
          FTextPathCharacterInteraction.CharacterAt(X, Y);
      FToggleSelectionModeOnClick := WasSelected and
        (FDocument.SelectionCount = 1) and
        (FDocument.SelectedIndex = FDragLayerIndex) and
        ((FDocument[FDragLayerIndex] is TScreenLayoutRectangleLineLayer) or
         ((FDocument[FDragLayerIndex] is TVectArtRectangleLayer) and
          not (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer)) or
         (FDocument[FDragLayerIndex] is TScreenLayoutArcLayer));
      // 選択済みの図形をつかんだ場合は複数選択を維持する。
      if not FDocument.IsLayerSelected(FDragLayerIndex) then
        FDocument.SelectedIndex := FDragLayerIndex;
      if FDocument[FDragLayerIndex].Locked or
        SelectionContainsLockedLayer then
      begin
        FDragLayerIndex := -1;
        Exit(False);
      end;
      FDragMode := vcdmMove;
      FDragStartBounds := SelectedLayersLogicalRect;
      FDragIsGroup := (FDocument.SelectionCount = 1) and
        (FDocument[FDragLayerIndex] is TScreenLayoutGroupLayer);
      FDragIsImage := (FDocument.SelectionCount = 1) and
        (FDocument[FDragLayerIndex] is TVectArtImageLayer);
      FDragIsPath := (FDocument.SelectionCount = 1) and
        (FDocument[FDragLayerIndex] is TVectArtPathLayer);
      FDragIsShape := (FDocument.SelectionCount = 1) and
        (FDocument[FDragLayerIndex] is TScreenLayoutShapeLayer);
      if FDragIsPath then
        FDragStartPathVertices := TVectArtPathLayer(
          FDocument[FDragLayerIndex]).Vertices
      else if FDragIsImage then
        FDragStartImagePoints := TVectArtImageLayer(
          FDocument[FDragLayerIndex]).Points
      else if FDragIsShape then
        FDragStartShapeContours := CloneScreenLayoutShapeContours(
          TScreenLayoutShapeLayer(FDocument[FDragLayerIndex]).Contours)
      else
        CaptureMoveSelection;
      FDocument.BeginDeferredNotification;
      FDeferredMoveNotification := True;
    end;
  end;
  FDragStartMouse := Point(X, Y);
  Result := True;
end;

function TVectArtCanvasInteraction.MapSelectedScreenPoint(const Point: TPoint;
  ToSource: Boolean): TPoint;
var Transform, Inverse: TScreenLayoutTransform; P: TPointF;
begin
  Result := Point;
  if (FDocument = nil) or (FDocument.SelectionCount <> 1) or
    (FDocument.SelectedIndex <= 0) or (FZoom <= 0) then Exit;
  Transform := FDocument[FDocument.SelectedIndex].Transform;
  if Transform.IsIdentity then Exit;
  if ToSource then
  begin
    if not Transform.Inverse(Inverse) then Exit;
    Transform := Inverse;
  end;
  P := Transform.Map(TPointF.Create(ToLogicalX(Point.X),ToLogicalY(Point.Y)));
  Result := System.Types.Point(ToScreenX(P.X),ToScreenY(P.Y));
end;

function TVectArtCanvasInteraction.MapSelectedScreenRect(const Bounds: TRect): TRect;
var P: TPoint;
begin
  Result := Bounds;
  if Bounds.IsEmpty then Exit;
  P := MapSelectedScreenPoint(Bounds.CenterPoint)-Bounds.CenterPoint;
  OffsetRect(Result,P.X,P.Y);
end;

function TVectArtCanvasInteraction.MouseDownSelectedVertex(
  Button: TMouseButton; Shift: TShiftState; X, Y: Integer;
  out CaptureNeeded: Boolean): Boolean;
var SourcePoint: TPoint;
begin
  Result := False;
  CaptureNeeded := False;
  if (FDocument = nil) or (FZoom <= 0) then
    Exit;
  SourcePoint := MapSelectedScreenPoint(Point(X,Y),True);
  X := SourcePoint.X;
  Y := SourcePoint.Y;
  if Button = mbRight then
  begin
    // 選択済み頂点への右クリックは、ツールに関係なく削除を優先する。
    if FPathInteraction.DeleteSelectedVertexAt(X, Y) or
      FShapeInteraction.DeleteSelectedVertexAt(X, Y) then
      Exit(True);
    if FPathInteraction.DeleteWidthPointAt(X, Y) then
      Exit(True);
    if FPathStructureEditingEnabled and
      FPathInteraction.DeleteVertexAt(X, Y) then
      Exit(True);
    if FShapeStructureEditingEnabled and
      FShapeInteraction.DeleteVertexAt(X, Y) then
      Exit(True);
    Exit;
  end;
  if Button <> mbLeft then
    Exit;
  if ssCtrl in Shift then
  begin
    if FPathInteraction.InsertWidthPointAt(X, Y) then
      Exit(True);
    Exit;
  end;
  if not SelectionContainsLockedLayer and
    FPathInteraction.BeginWidthHandleDragAt(X, Y) then
  begin
    FDragMode := vcdmPathWidth;
    FDragStartMouse := Point(X, Y);
    CaptureNeeded := True;
    Exit(True);
  end;
  if FShapeStructureEditingEnabled and
    FShapeInteraction.ApplyVertexKindAt(X, Y) then
    Exit(True);
  if FPathStructureEditingEnabled and
    FPathInteraction.BeginBezierHandleDragAt(X, Y) then
  begin
    FDragMode := vcdmPathBezierHandle;
    FDragStartMouse := Point(X, Y);
    CaptureNeeded := True;
    Exit(True);
  end;
  if FShapeStructureEditingEnabled and
    FShapeInteraction.BeginBezierHandleDragAt(X, Y) then
  begin
    FDragMode := vcdmShapeBezierHandle;
    FDragStartMouse := Point(X, Y);
    CaptureNeeded := True;
    Exit(True);
  end;
  if not SelectionContainsLockedLayer and
    FPathInteraction.BeginVertexDragAt(X, Y) then
  begin
    FDragMode := vcdmPathVertex;
    FDragStartMouse := Point(X, Y);
    CaptureNeeded := True;
    Exit(True);
  end;
  if not SelectionContainsLockedLayer and
    FShapeInteraction.BeginVertexDragAt(X, Y) then
  begin
    FDragMode := vcdmShapeVertex;
    FDragStartMouse := Point(X, Y);
    CaptureNeeded := True;
    Exit(True);
  end;
  if FShapeStructureEditingEnabled and
    FShapeInteraction.InsertVertexAt(X, Y) then
    Exit(True);
  if FPathStructureEditingEnabled and
    FPathInteraction.InsertVertexAt(X, Y) then
    Exit(True);
end;

function TVectArtCanvasInteraction.MouseMove(Shift: TShiftState;
  X, Y: Integer): Boolean;
var
  SourcePoint: TPoint;
  ArcLayer: TScreenLayoutArcLayer;
  ArcShapeLayer: TScreenLayoutEllipseArcShapeLayer;
  CenterX: Single;
  CenterY: Single;
  CurrentMouseAngle: Single;
  DesiredRotation: Single;
  DeltaRatio: Single;
  DX: Single;
  DY: Single;
  I: Integer;
  ImagePointIndex: Integer;
  IncrementRotation: Single;
  NewBounds: TRectF;
  NewImagePoints: TVectArtImagePoints;
  NewPathVertices: TArray<TScreenLayoutVertex>;
  NewShapeContours: TArray<TScreenLayoutContour>;
  ImageBounds: TRectF;
  PathBounds: TRectF;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  RectangleLayer: TVectArtRectangleLayer;
  LocalPoint: TPointF;
  LocalStartPoint: TPointF;
  MaximumRadius: Single;
  NewRadii: TScreenLayoutCornerRadii;
  Radius: Single;
  RoundedBounds: TRectF;
  RoundedRotation: Single;
  ShapeBounds: TRectF;
  TextCenter: TPointF;
  TextData: TScreenLayoutTextData;
  SnappedDelta: TPointF;
begin
  Result := False;
  if FDragMode = vcdmNone then
    Exit;
  if not (ssLeft in Shift) then
  begin
    EndDrag;
    Exit(True);
  end;
  if FDragMode = vcdmRangeSelect then
  begin
    FRangeCurrent := Point(X, Y);
    Exit(True);
  end;
  if FDragMode = vcdmPathWidth then
  begin
    SourcePoint := MapSelectedScreenPoint(Point(X, Y), True);
    FPathInteraction.DragWidthTo(SourcePoint.X, SourcePoint.Y);
    FSnapGuides := nil;
    Exit(True);
  end;
  if FDragMode in [vcdmPathVertex, vcdmPathBezierHandle] then
  begin
    SourcePoint := MapSelectedScreenPoint(Point(X,Y),True);
    if SourcePoint <> Point(X,Y) then Shift := Shift + [ssAlt];
    X := SourcePoint.X; Y := SourcePoint.Y;
    if FDragMode = vcdmPathVertex then
      AdjustVertexSnapPoint(Shift, X, Y)
    else
      FSnapGuides := nil;
    FPathInteraction.DragTo(Shift, X, Y);
    Exit(True);
  end;
  if FDragMode in [vcdmShapeVertex, vcdmShapeBezierHandle] then
  begin
    SourcePoint := MapSelectedScreenPoint(Point(X,Y),True);
    if SourcePoint <> Point(X,Y) then Shift := Shift + [ssAlt];
    X := SourcePoint.X; Y := SourcePoint.Y;
    if FDragMode = vcdmShapeVertex then
      AdjustVertexSnapPoint(Shift, X, Y)
    else
      FSnapGuides := nil;
    FShapeInteraction.DragTo(Shift, X, Y);
    Exit(True);
  end;
  if FDragMode in [vcdmTextPathCharacterMove,
    vcdmTextPathCharacterResize] then
  begin
    if FTextPathCharacterInteraction.DragTo(Shift, X, Y) then
      FMoveOccurred := True;
    Exit(True);
  end;
  if FDragMode in [vcdmTextLetterSpacing, vcdmTextLineSpacing,
    vcdmTextIndividualLetterSpacing] then
  begin
    if Length(FTextSpacingLayerIndices) = 0 then
      Exit(True);
    TextCenter := FTextSpacingCenter;
    LocalPoint := RotatePointAround(TPointF.Create(ToLogicalX(X),
      ToLogicalY(Y)), TextCenter, -FTextSpacingRotation);
    LocalStartPoint := RotatePointAround(TPointF.Create(
      ToLogicalX(FDragStartMouse.X), ToLogicalY(FDragStartMouse.Y)),
      TextCenter, -FTextSpacingRotation);
    if FDragMode in [vcdmTextLetterSpacing,
      vcdmTextIndividualLetterSpacing] then
      DeltaRatio := (LocalPoint.X - LocalStartPoint.X) /
        FTextSpacingFontSize
    else
      DeltaRatio := (LocalPoint.Y - LocalStartPoint.Y) /
        FTextSpacingFontSize;
    if ssShift in Shift then
      DeltaRatio := DeltaRatio * 0.2;
    FDocument.BeginUpdate;
    try
      for I := 0 to High(FTextSpacingLayerIndices) do
      begin
        TextData := FTextSpacingStartData[I];
        if FDragMode = vcdmTextLetterSpacing then
          TextData.LetterSpacingRatio := EnsureRange(
            TextData.LetterSpacingRatio + DeltaRatio,
            SCREEN_LAYOUT_TEXT_LETTER_SPACING_MIN,
            SCREEN_LAYOUT_TEXT_LETTER_SPACING_MAX)
        else if FDragMode = vcdmTextLineSpacing then
          TextData.LineSpacingRatio := EnsureRange(
            TextData.LineSpacingRatio + DeltaRatio,
            SCREEN_LAYOUT_TEXT_LINE_SPACING_MIN,
            SCREEN_LAYOUT_TEXT_LINE_SPACING_MAX)
        else
        begin
          TextData.IndividualLetterSpacingRatios := Copy(
            FTextSpacingStartData[I].IndividualLetterSpacingRatios);
          if Length(TextData.IndividualLetterSpacingRatios) <=
            FTextSpacingGapIndex then
            SetLength(TextData.IndividualLetterSpacingRatios,
              FTextSpacingGapIndex + 1);
          TextData.IndividualLetterSpacingRatios[FTextSpacingGapIndex] :=
            EnsureRange(
              TextData.IndividualLetterSpacingRatios[
                FTextSpacingGapIndex] + DeltaRatio,
              SCREEN_LAYOUT_TEXT_LETTER_SPACING_MIN -
                TextData.LetterSpacingRatio,
              SCREEN_LAYOUT_TEXT_LETTER_SPACING_MAX -
                TextData.LetterSpacingRatio);
        end;
        FDocument.SetTextData(FTextSpacingLayerIndices[I], TextData);
      end;
    finally
      FDocument.EndUpdate;
    end;
    Exit(True);
  end;
  if FDragMode in [vcdmArcStartAngle, vcdmArcEndAngle] then
  begin
    if (FDragLayerIndex <= 0) or
      not ((FDocument[FDragLayerIndex] is TScreenLayoutArcLayer) or
        (FDocument[FDragLayerIndex] is TScreenLayoutEllipseArcShapeLayer)) then
      Exit(True);
    if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
    begin
      ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
      CurrentMouseAngle := ScreenLayoutEllipseAngleAtPoint(ArcLayer.Bounds,
        ArcLayer.RotationDegrees,
        TPointF.Create(ToLogicalX(X), ToLogicalY(Y)));
    end
    else
    begin
      ArcShapeLayer := TScreenLayoutEllipseArcShapeLayer(
        FDocument[FDragLayerIndex]);
      CurrentMouseAngle := ScreenLayoutEllipseAngleAtPoint(
        ArcShapeLayer.Bounds, ArcShapeLayer.RotationDegrees,
        TPointF.Create(ToLogicalX(X), ToLogicalY(Y)));
    end;
    if FDragMode = vcdmArcStartAngle then
      if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
        FDocument.SetArcAngles(FDragLayerIndex, CurrentMouseAngle,
          ClockwiseAngleDelta(CurrentMouseAngle,
            FArcStartAngle + FArcStartSweep))
      else
        FDocument.SetEllipseArcShapeAngles(FDragLayerIndex,
          CurrentMouseAngle, ClockwiseAngleDelta(CurrentMouseAngle,
            FArcStartAngle + FArcStartSweep))
    else
      if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
        FDocument.SetArcAngles(FDragLayerIndex, FArcStartAngle,
          ClockwiseAngleDelta(FArcStartAngle, CurrentMouseAngle))
      else
        FDocument.SetEllipseArcShapeAngles(FDragLayerIndex, FArcStartAngle,
          ClockwiseAngleDelta(FArcStartAngle, CurrentMouseAngle));
    Exit(True);
  end;
  if FDragMode = vcdmRoundedRadius then
  begin
    if (FDragLayerIndex <= 0) or not RoundedRectangleValues(
      FDocument[FDragLayerIndex], RoundedBounds, NewRadii,
      RoundedRotation) then
      Exit(True);
    CenterX := (RoundedBounds.Left + RoundedBounds.Right) * 0.5;
    CenterY := (RoundedBounds.Top + RoundedBounds.Bottom) * 0.5;
    LocalPoint := RotatePointAround(TPointF.Create(ToLogicalX(X),
      ToLogicalY(Y)), TPointF.Create(CenterX, CenterY),
      -RoundedRotation);
    LocalStartPoint := RotatePointAround(TPointF.Create(
      ToLogicalX(FDragStartMouse.X), ToLogicalY(FDragStartMouse.Y)),
      TPointF.Create(CenterX, CenterY), -RoundedRotation);
    Radius := EnsureRange(FRoundedRadiusStartValue.TopLeft +
      LocalPoint.X - LocalStartPoint.X, 0.0,
      Min(RoundedBounds.Width, RoundedBounds.Height) * 0.5);
    if FDocument[FDragLayerIndex] is
      TScreenLayoutRoundedRectangleLineLayer then
      FDocument.SetRoundedRectangleLineCornerRadii(FDragLayerIndex,
        UniformScreenLayoutCornerRadii(Radius))
    else
      FDocument.SetRoundedRectangleCornerRadii(FDragLayerIndex,
        UniformScreenLayoutCornerRadii(Radius));
    Exit(True);
  end;
  if FDragMode = vcdmRoundedCornerRadius then
  begin
    if (FDragLayerIndex <= 0) or not RoundedRectangleValues(
      FDocument[FDragLayerIndex], RoundedBounds, NewRadii,
      RoundedRotation) or
      (FSelectedRoundedCorner = slrcNone) then
      Exit(True);
    CenterX := (RoundedBounds.Left + RoundedBounds.Right) * 0.5;
    CenterY := (RoundedBounds.Top + RoundedBounds.Bottom) * 0.5;
    LocalPoint := RotatePointAround(TPointF.Create(ToLogicalX(X),
      ToLogicalY(Y)), TPointF.Create(CenterX, CenterY),
      -RoundedRotation);
    case FSelectedRoundedCorner of
      slrcTopLeft:
        begin
          Radius := ((LocalPoint.X - RoundedBounds.Left) +
            (LocalPoint.Y - RoundedBounds.Top)) * 0.5;
          MaximumRadius := Min(
            RoundedBounds.Width - NewRadii.TopRight,
            RoundedBounds.Height - NewRadii.BottomLeft);
          NewRadii.TopLeft := EnsureRange(Radius, 0.0,
            Max(MaximumRadius, 0.0));
        end;
      slrcTopRight:
        begin
          Radius := ((RoundedBounds.Right - LocalPoint.X) +
            (LocalPoint.Y - RoundedBounds.Top)) * 0.5;
          MaximumRadius := Min(
            RoundedBounds.Width - NewRadii.TopLeft,
            RoundedBounds.Height - NewRadii.BottomRight);
          NewRadii.TopRight := EnsureRange(Radius, 0.0,
            Max(MaximumRadius, 0.0));
        end;
      slrcBottomRight:
        begin
          Radius := ((RoundedBounds.Right - LocalPoint.X) +
            (RoundedBounds.Bottom - LocalPoint.Y)) * 0.5;
          MaximumRadius := Min(
            RoundedBounds.Width - NewRadii.BottomLeft,
            RoundedBounds.Height - NewRadii.TopRight);
          NewRadii.BottomRight := EnsureRange(Radius, 0.0,
            Max(MaximumRadius, 0.0));
        end;
      slrcBottomLeft:
        begin
          Radius := ((LocalPoint.X - RoundedBounds.Left) +
            (RoundedBounds.Bottom - LocalPoint.Y)) * 0.5;
          MaximumRadius := Min(
            RoundedBounds.Width - NewRadii.BottomRight,
            RoundedBounds.Height - NewRadii.TopLeft);
          NewRadii.BottomLeft := EnsureRange(Radius, 0.0,
            Max(MaximumRadius, 0.0));
        end;
    end;
    if FDocument[FDragLayerIndex] is
      TScreenLayoutRoundedRectangleLineLayer then
      FDocument.SetRoundedRectangleLineCornerRadii(FDragLayerIndex, NewRadii)
    else
      FDocument.SetRoundedRectangleCornerRadii(FDragLayerIndex, NewRadii);
    Exit(True);
  end;
  if FDragMode = vcdmMove then
  begin
    if (Abs(X - FDragStartMouse.X) < MOVE_DRAG_THRESHOLD) and
      (Abs(Y - FDragStartMouse.Y) < MOVE_DRAG_THRESHOLD) then
      Exit(True);
    FMoveOccurred := True;
    DX := (X - FDragStartMouse.X) / FZoom;
    DY := (Y - FDragStartMouse.Y) / FZoom;
    FSnapGuides := nil;
    if not (ssAlt in Shift) and SnapScreenLayoutMove(FDocument,
      FDragStartBounds, TPointF.Create(DX, DY), FZoom, SnappedDelta,
      FSnapGuides) then
    begin
      DX := SnappedDelta.X;
      DY := SnappedDelta.Y;
    end;
    if FDragIsImage then
    begin
      for I := 0 to High(NewImagePoints) do
        NewImagePoints[I] := TPointF.Create(
          FDragStartImagePoints[I].X + DX,
          FDragStartImagePoints[I].Y + DY);
      FDocument.SetImagePoints(FDragLayerIndex, NewImagePoints);
      Exit(True);
    end;
    if FDragIsPath then
    begin
      NewPathVertices := TranslateScreenLayoutPathVertices(
        FDragStartPathVertices, DX, DY);
      FDocument.SetPathVertices(FDragLayerIndex, NewPathVertices);
      Exit(True);
    end;
    if FDragIsShape then
    begin
      NewShapeContours := TranslateScreenLayoutShapeContours(
        FDragStartShapeContours, DX, DY);
      FDocument.SetShapeContours(FDragLayerIndex, NewShapeContours);
      Exit(True);
    end;
    for I := 0 to High(FMoveLayerIndices) do
    begin
      NewBounds := FMoveStartBounds[I];
      NewBounds.Offset(DX, DY);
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
          FMoveStartImagePoints[I][ImagePointIndex].X + DX,
          FMoveStartImagePoints[I][ImagePointIndex].Y + DY);
      FDocument.SetImagePoints(FMoveImageLayerIndices[I], NewImagePoints);
    end;
    for I := 0 to High(FMovePathLayerIndices) do
    begin
      NewPathVertices := TranslateScreenLayoutPathVertices(
        FMoveStartPathVertices[I], DX, DY);
      FDocument.SetPathVertices(FMovePathLayerIndices[I], NewPathVertices);
    end;
    for I := 0 to High(FMoveShapeLayerIndices) do
    begin
      NewShapeContours := TranslateScreenLayoutShapeContours(
        FMoveStartShapeContours[I], DX, DY);
      FDocument.SetShapeContours(FMoveShapeLayerIndices[I],
        NewShapeContours);
    end;
    if Length(FMoveGroupLayerIndices) > 0 then
    begin
      for I := 0 to High(FMoveGroupLayerIndices) do
        TranslateScreenLayoutLayer(FDocument[FMoveGroupLayerIndices[I]],
          DX - FMoveGroupDX, DY - FMoveGroupDY);
      FMoveGroupDX := DX;
      FMoveGroupDY := DY;
      FDocument.Changed;
    end;
    Exit(True);
  end
  else if FDragMode = vcdmRotate then
  begin
    FRotationSnapped := False;
    if FDragLayerIndex <= 0 then
      Exit(True);
    if FDragIsGroup and
      (FDocument[FDragLayerIndex] is TScreenLayoutGroupLayer) then
    begin
      CenterX := ToScreenX(FGroupRotationCenter.X);
      CenterY := ToScreenY(FGroupRotationCenter.Y);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      IncrementRotation := DesiredRotation - FGroupRotationDegrees;
      RotateScreenLayoutLayer(FDocument[FDragLayerIndex],
        FGroupRotationCenter, IncrementRotation);
      FGroupRotationDegrees := DesiredRotation;
      FDocument.Changed;
      Exit(True);
    end;
    if FDragIsImage and
      (FDocument[FDragLayerIndex] is TVectArtImageLayer) then
    begin
      ImageBounds := ImagePointsBounds(FDragStartImagePoints);
      CenterX := ToScreenX((ImageBounds.Left + ImageBounds.Right) * 0.5);
      CenterY := ToScreenY((ImageBounds.Top + ImageBounds.Bottom) * 0.5);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      for I := 0 to High(NewImagePoints) do
        NewImagePoints[I] := RotatePointAround(FDragStartImagePoints[I],
          TPointF.Create((ImageBounds.Left + ImageBounds.Right) * 0.5,
            (ImageBounds.Top + ImageBounds.Bottom) * 0.5),
          DesiredRotation);
      FDocument.SetImagePoints(FDragLayerIndex, NewImagePoints);
      Exit(True);
    end;
    if FDragIsPath and
      (FDocument[FDragLayerIndex] is TVectArtPathLayer) then
    begin
      PathBounds := ScreenLayoutPathVerticesBounds(FDragStartPathVertices);
      CenterX := ToScreenX((PathBounds.Left + PathBounds.Right) * 0.5);
      CenterY := ToScreenY((PathBounds.Top + PathBounds.Bottom) * 0.5);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      NewPathVertices := RotateScreenLayoutPathVertices(
        FDragStartPathVertices,
        TPointF.Create((PathBounds.Left + PathBounds.Right) * 0.5,
          (PathBounds.Top + PathBounds.Bottom) * 0.5),
        DesiredRotation);
      FDocument.SetPathVertices(FDragLayerIndex, NewPathVertices);
      Exit(True);
    end;
    if FDragIsShape and
      (FDocument[FDragLayerIndex] is TScreenLayoutShapeLayer) then
    begin
      ShapeBounds := ScreenLayoutShapeContoursBounds(
        FDragStartShapeContours);
      CenterX := ToScreenX((ShapeBounds.Left + ShapeBounds.Right) * 0.5);
      CenterY := ToScreenY((ShapeBounds.Top + ShapeBounds.Bottom) * 0.5);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      NewShapeContours := RotateScreenLayoutShapeContours(
        FDragStartShapeContours,
        TPointF.Create((ShapeBounds.Left + ShapeBounds.Right) * 0.5,
          (ShapeBounds.Top + ShapeBounds.Bottom) * 0.5),
        DesiredRotation);
      FDocument.SetShapeContours(FDragLayerIndex, NewShapeContours);
      Exit(True);
    end;
    if FDragIsTextPath and
      (FDocument[FDragLayerIndex] is TScreenLayoutTextPathLayer) then
    begin
      CenterX := ToScreenX(FDragStartBounds.CenterPoint.X);
      CenterY := ToScreenY(FDragStartBounds.CenterPoint.Y);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      NewPathVertices := RotateScreenLayoutPathVertices(
        FDragStartPathVertices, FDragStartBounds.CenterPoint,
        DesiredRotation);
      FDocument.BeginUpdate;
      try
        FDocument.SetPathVertices(FDragLayerIndex, NewPathVertices);
        FDocument.SetRectangleRotation(FDragLayerIndex,
          FRotationStartValue + DesiredRotation);
      finally
        FDocument.EndUpdate;
      end;
      Exit(True);
    end;
    if FDocument[FDragLayerIndex] is TScreenLayoutRectangleLineLayer then
    begin
      RectangleLine := TScreenLayoutRectangleLineLayer(
        FDocument[FDragLayerIndex]);
      CenterX := ToScreenX((RectangleLine.Bounds.Left +
        RectangleLine.Bounds.Right) * 0.5);
      CenterY := ToScreenY((RectangleLine.Bounds.Top +
        RectangleLine.Bounds.Bottom) * 0.5);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      FDocument.SetRectangleLineRotation(FDragLayerIndex,
        FRotationStartValue + DesiredRotation);
      Exit(True);
    end;
    if FDocument[FDragLayerIndex] is TScreenLayoutArcLayer then
    begin
      ArcLayer := TScreenLayoutArcLayer(FDocument[FDragLayerIndex]);
      CenterX := ToScreenX((ArcLayer.Bounds.Left +
        ArcLayer.Bounds.Right) * 0.5);
      CenterY := ToScreenY((ArcLayer.Bounds.Top +
        ArcLayer.Bounds.Bottom) * 0.5);
      CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
      DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
        FRotationStartMouseAngle, FRotationStartValue, Shift,
        FRotationSnapped);
      FDocument.SetArcRotation(FDragLayerIndex,
        FRotationStartValue + DesiredRotation);
      Exit(True);
    end;
    if not (FDocument[FDragLayerIndex] is TVectArtRectangleLayer) then
      Exit(True);
    RectangleLayer := TVectArtRectangleLayer(FDocument[FDragLayerIndex]);
    CenterX := ToScreenX((RectangleLayer.Bounds.Left +
      RectangleLayer.Bounds.Right) * 0.5);
    CenterY := ToScreenY((RectangleLayer.Bounds.Top +
      RectangleLayer.Bounds.Bottom) * 0.5);
    CurrentMouseAngle := RadToDeg(ArcTan2(Y - CenterY, X - CenterX));
    DesiredRotation := ScreenLayoutRotationDragDelta(CurrentMouseAngle,
      FRotationStartMouseAngle, FRotationStartValue, Shift,
      FRotationSnapped);
    FDocument.SetRectangleRotation(FDragLayerIndex,
      FRotationStartValue + DesiredRotation);
    Exit(True);
  end
  else if FDragIsImage then
  begin
    FSnapGuides := nil;
    ApplyImageResize(X, Y)
  end
  else
  begin
    AdjustResizeSnapPoint(Shift, X, Y);
    ApplyResizeSelection(Shift, X, Y);
  end;
  Result := True;
end;

function TVectArtCanvasInteraction.MouseUp(Button: TMouseButton): Boolean;
var
  ClickSelectionChanged: Boolean;
  TargetIndex: Integer;
begin
  Result := (Button = mbLeft) and (FDragMode <> vcdmNone);
  if Result then
  begin
    ClickSelectionChanged := False;
    if FDragMode = vcdmRangeSelect then
      ApplyRangeSelection;
    if FDragMode in [vcdmPathVertex, vcdmPathBezierHandle,
      vcdmPathWidth] then
      FPathInteraction.CommitDrag
    else if FDragMode in [vcdmShapeVertex, vcdmShapeBezierHandle] then
      FShapeInteraction.CommitDrag
    else if FDragMode in [vcdmMove, vcdmResize] then
      if FDragIsGroup and (FDragMode = vcdmResize) then
      begin
        if (FEditHistory <> nil) and
          (not SameValue(FDragStartBounds.Left,
              FDragCurrentGroupBounds.Left) or
           not SameValue(FDragStartBounds.Top,
              FDragCurrentGroupBounds.Top) or
           not SameValue(FDragStartBounds.Right,
              FDragCurrentGroupBounds.Right) or
           not SameValue(FDragStartBounds.Bottom,
              FDragCurrentGroupBounds.Bottom)) then
          FEditHistory.AddApplied(TScreenLayoutScaleLayerCommand.Create(
            FDocument, FDocument[FDragLayerIndex], FDragStartBounds,
            FDragCurrentGroupBounds));
      end
      else if FDragIsImage then
        CommitImagePointsCommand
      else if FDragIsPath then
        CommitPathVerticesCommand
      else if FDragIsShape then
        CommitShapeContoursCommand
      else if FDragIsText then
        CommitTextResizeCommand
      else
        CommitBoundsCommand;
    if FDragMode = vcdmRotate then
      if FDragIsGroup then
      begin
        if (FEditHistory <> nil) and
          not SameValue(FGroupRotationDegrees, 0.0) then
          FEditHistory.AddApplied(TScreenLayoutRotateLayerCommand.Create(
            FDocument, FDocument[FDragLayerIndex], FGroupRotationCenter,
            FGroupRotationDegrees));
      end
      else if FDragIsImage then
        CommitImagePointsCommand
      else if FDragIsPath then
        CommitPathVerticesCommand
      else if FDragIsShape then
        CommitShapeContoursCommand
      else if FDragIsTextPath then
        CommitTextPathRotationCommand
      else
        CommitRotationCommand;
    if FDragMode in [vcdmRoundedRadius, vcdmRoundedCornerRadius] then
      CommitRoundedRadiusCommand;
    if FDragMode in [vcdmArcStartAngle, vcdmArcEndAngle] then
      CommitArcAnglesCommand;
    if FDragMode in [vcdmTextLetterSpacing, vcdmTextLineSpacing,
      vcdmTextIndividualLetterSpacing] then
      CommitTextSpacingCommand;
    if FDragMode in [vcdmTextPathCharacterMove,
      vcdmTextPathCharacterResize] then
      FTextPathCharacterInteraction.CommitDrag;
    if (FDragMode = vcdmMove) and not FMoveOccurred then
    begin
      if FSelectBehindOnClick then
        TargetIndex := NextLayerBehindAt(FDragStartMouse.X,
          FDragStartMouse.Y, FDragLayerIndex)
      else
        TargetIndex := FClickTopLayerIndex;
      if TargetIndex > 0 then
      begin
        ClickSelectionChanged := FSelectBehindOnClick or
          (FDocument.SelectionCount <> 1) or
          (FDocument.SelectedIndex <> TargetIndex);
        if (FDocument.SelectionCount <> 1) or
          (FDocument.SelectedIndex <> TargetIndex) then
          FDocument.SelectedIndex := TargetIndex;
      end;
    end;
    if FToggleSelectionModeOnClick and not FMoveOccurred and
      not ClickSelectionChanged then
      FAxisAlignedSelection := not FAxisAlignedSelection;
    if (FTextPathCharacterClickCandidate >= 0) and not FMoveOccurred and
      not ClickSelectionChanged then
      FTextPathCharacterInteraction.SelectedCharacter :=
        FTextPathCharacterClickCandidate;
    EndDrag;
  end;
end;

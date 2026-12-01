// Direct2Dを使えない場合に、文書と編集用ガイドをGDIで描画する。
procedure TVectArtCanvasControl.PaintGDI;
var
  ArcHandles: TScreenLayoutArcAngleHandles;
  TextSpacingHandles: TScreenLayoutTextSpacingHandles;
  TextIndividualGapIndex: Integer;
  TextIndividualHandle: TScreenLayoutTextIndividualSpacingHandle;
  TextIndividualHandles: TArray<TScreenLayoutTextIndividualSpacingHandle>;
  TextSpacingIsLetter: Boolean;
  TextSpacingRatio: Single;
  ArcLayer: TScreenLayoutArcLayer;
  ArcPreview: TArray<TPoint>;
  BezierHandles: TScreenLayoutBezierHandles;
  CanvasLayer: TVectArtCanvasLayer;
  CreationRect: TRect;
  CellRect: TRect;
  Column: Integer;
  ColumnEnd: Integer;
  ColumnStart: Integer;
  CornerHandle: TScreenLayoutRoundedCornerHandle;
  CornerHandles: TArray<TScreenLayoutRoundedCornerHandle>;
  Handle: TVectArtSelectionHandle;
  RotationHandleIndex: Integer;
  RotationArcPoints: TArray<TPoint>;
  RotationArrowPoints: TArray<TPoint>;
  RotationMarkColor: TColor;
  I: Integer;
  ImageLayer: TVectArtImageLayer;
  Layer: TVectArtLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  LayerRect: TRect;
  LineEnd: TPoint;
  LineStart: TPoint;
  PathGuidePoints: TArray<TPoint>;
  PathPreview: TArray<TPoint>;
  PathWidthHandle: TScreenLayoutPathWidthHandle;
  PathWidthHandles: TArray<TScreenLayoutPathWidthHandle>;
  PathWidthScales: TArray<Single>;
  PathVertexRects: TArray<TRect>;
  PreviewRadius: Integer;
  SelectedShapeVertexRect: TRect;
  ShapeKindButtons: TArray<TScreenLayoutVertexKindButton>;
  ShapeKindIconPoints: TArray<TPoint>;
  ShapeVertexRects: TArray<TRect>;
  LogicalQuad: TVectArtQuad;
  PathLayer: TVectArtPathLayer;
  PathVertices: TArray<TScreenLayoutVertex>;
  RectangleLayer: TVectArtRectangleLayer;
  ShapeLayer: TScreenLayoutShapeLayer;
  RotatedBounds: TRectF;
  RangeRect: TRect;
  RadiusHandlePoints: TArray<TPoint>;
  RadiusHandleRect: TRect;
  Row: Integer;
  RowEnd: Integer;
  RowStart: Integer;
  CharacterGeometry: TVectArtSelectionGeometry;
  SelectionGeometry: TVectArtSelectionGeometry;
  SelectionFrameOffsetPixels: Integer;
  SelectionLayerRect: TRect;
  SelectionLocked: Boolean;
  ScreenQuad: TVectArtScreenQuad;
  ShadowBounds: TRect;
  VisibleCanvasBounds: TRect;
begin
  SelectionLayerRect := TRect.Empty;
  SelectionFrameOffsetPixels := SelectionFrameOffset(0, FZoom);
  SelectionLocked := False;
  Canvas.Brush.Style := bsSolid;
  Canvas.Brush.Color := COLOR_EDITOR_SURROUND;
  Canvas.FillRect(ClientRect);
  ShadowBounds := FCanvasBounds;
  OffsetRect(ShadowBounds, CANVAS_SHADOW_OFFSET, CANVAS_SHADOW_OFFSET);
  Canvas.Brush.Color := COLOR_CANVAS_SHADOW;
  Canvas.FillRect(ShadowBounds);

  CanvasLayer := nil;
  if FDocument <> nil then
    CanvasLayer := FDocument.CanvasLayer;
  if HasReferenceBackground then
  begin
    Canvas.StretchDraw(FCanvasBounds, FReferenceBackground);
  end
  else if (CanvasLayer <> nil) and CanvasLayer.Visible and
    not CanvasLayer.Transparent then
  begin
    Canvas.Brush.Color := CanvasLayer.BackgroundColor;
    Canvas.FillRect(FCanvasBounds);
  end
  else
  begin
    if IntersectRect(VisibleCanvasBounds, FCanvasBounds, ClientRect) then
    begin
      ColumnStart := (VisibleCanvasBounds.Left - FCanvasBounds.Left) div
        TRANSPARENCY_CELL;
      ColumnEnd := (VisibleCanvasBounds.Right - 1 - FCanvasBounds.Left) div
        TRANSPARENCY_CELL;
      RowStart := (VisibleCanvasBounds.Top - FCanvasBounds.Top) div
        TRANSPARENCY_CELL;
      RowEnd := (VisibleCanvasBounds.Bottom - 1 - FCanvasBounds.Top) div
        TRANSPARENCY_CELL;
      for Row := RowStart to RowEnd do
        for Column := ColumnStart to ColumnEnd do
        begin
          CellRect := Rect(
            FCanvasBounds.Left + Column * TRANSPARENCY_CELL,
            FCanvasBounds.Top + Row * TRANSPARENCY_CELL,
            Min(FCanvasBounds.Left + (Column + 1) * TRANSPARENCY_CELL,
              FCanvasBounds.Right),
            Min(FCanvasBounds.Top + (Row + 1) * TRANSPARENCY_CELL,
              FCanvasBounds.Bottom));
          if Odd(Row + Column) then
            Canvas.Brush.Color := COLOR_TRANSPARENT_A
          else
            Canvas.Brush.Color := COLOR_TRANSPARENT_B;
          Canvas.FillRect(CellRect);
        end;
    end;
  end;

  DrawPremultipliedBitmap(Canvas, FCanvasBounds, FRenderCache.Bitmap);
  DrawCanvasCropMarks(Canvas, FCanvasBounds);
  if (FEditorState <> nil) and (FEditorState.OpenGroup <> nil) and
    TryGetScreenLayoutLayerBounds(FEditorState.OpenGroup,
      RotatedBounds) then
  begin
    LayerRect := Rect(ToScreenX(RotatedBounds.Left),
      ToScreenY(RotatedBounds.Top), ToScreenX(RotatedBounds.Right),
      ToScreenY(RotatedBounds.Bottom));
    InflateRect(LayerRect, 5, 5);
    DrawOverlayFrameRect(Canvas, LayerRect, COLOR_OPEN_GROUP, psDash);
  end;
  if (FEditorState <> nil) and (FEditorState.OpenGroupChild <> nil) and
    not EditingTextPath and
    TryGetOpenGroupSelectionBounds(FEditorState, RotatedBounds) then
  begin
    LayerRect := Rect(ToScreenX(RotatedBounds.Left),
      ToScreenY(RotatedBounds.Top), ToScreenX(RotatedBounds.Right),
      ToScreenY(RotatedBounds.Bottom));
    SelectionGeometry := BuildSelectionGeometry(LayerRect,
      SelectionFrameOffset(0, FZoom));
    FTransformInteraction.Configure(FDocument, EditHistory, FEditorState, FCanvasBounds, FZoom);
    if FTransformInteraction.Active or FTransformInteraction.HasTransformedSelection then
      FTransformInteraction.Geometry(SelectionGeometry);
    DrawOverlayPolyline(Canvas, SelectionGeometry.FramePoints);
    if OpenGroupSelectionEditable(FEditorState) then
    begin
      for Handle := vshTopLeft to vshLeft do
      begin
        DrawOverlayHandleRect(Canvas,
          SelectionGeometry.Handles[Handle]);
      end;
      DrawOverlayLine(Canvas, SelectionGeometry.RotationStem[0],
        SelectionGeometry.RotationStem[1]);
      DrawOverlayHandleEllipse(Canvas,
        SelectionGeometry.PrimaryRotationHandle, clWhite,
        COLOR_ROTATION_MARK);
    end;
  end;

  if FDocument <> nil then
    for I := 1 to FDocument.LayerCount - 1 do
    begin
      Layer := FDocument[I];
      if not Layer.Visible or
        not ((Layer is TScreenLayoutGroupLayer) or
          (Layer is TScreenLayoutRectangleLineLayer) or
          (Layer is TVectArtRectangleLayer) or
          (Layer is TScreenLayoutArcLayer) or
          (Layer is TVectArtPathLayer) or
          (Layer is TScreenLayoutShapeLayer) or
          (Layer is TVectArtImageLayer)) then
        Continue;
      if Layer is TScreenLayoutGroupLayer then
      begin
        if not TryGetScreenLayoutLayerBounds(Layer, RotatedBounds) then
          Continue;
      end
      else if Layer is TScreenLayoutRectangleLineLayer then
      begin
        RectangleLine := TScreenLayoutRectangleLineLayer(Layer);
        RotatedBounds := QuadBounds(RectangleCorners(RectangleLine.Bounds,
          RectangleLine.RotationDegrees));
        SelectionFrameOffsetPixels := Max(SelectionFrameOffsetPixels,
          SelectionFrameOffset(RectangleLine.StrokeWidth, FZoom));
      end
      else if Layer is TScreenLayoutTextPathLayer then
      begin
        if not TryGetScreenLayoutTextPathBounds(
          TScreenLayoutTextPathLayer(Layer), RotatedBounds) then
          Continue;
      end
      else if Layer is TScreenLayoutArcLayer then
      begin
        ArcLayer := TScreenLayoutArcLayer(Layer);
        RotatedBounds := ScreenLayoutEllipseBounds(ArcLayer.Bounds,
          ArcLayer.RotationDegrees);
        SelectionFrameOffsetPixels := Max(SelectionFrameOffsetPixels,
          SelectionFrameOffset(ArcLayer.StrokeWidth, FZoom));
      end
      else if Layer is TVectArtRectangleLayer then
      begin
        RectangleLayer := TVectArtRectangleLayer(Layer);
        RotatedBounds := QuadBounds(RectangleCorners(RectangleLayer.Bounds,
          RectangleLayer.RotationDegrees));
      end
      else if Layer is TVectArtPathLayer then
      begin
        PathLayer := TVectArtPathLayer(Layer);
        RotatedBounds := ScreenLayoutPathVerticesBounds(PathLayer.Vertices);
        if not PathLayer.Closed then
          SelectionFrameOffsetPixels := Max(SelectionFrameOffsetPixels,
            SelectionFrameOffset(PathLayer.StrokeWidth, FZoom));
      end
      else if Layer is TScreenLayoutShapeLayer then
      begin
        ShapeLayer := TScreenLayoutShapeLayer(Layer);
        RotatedBounds := ScreenLayoutShapeContoursBounds(
          ShapeLayer.Contours);
        SelectionFrameOffsetPixels := Max(SelectionFrameOffsetPixels,
          SelectionFrameOffset(ShapeLayer.StrokeWidth, FZoom));
      end
      else
      begin
        ImageLayer := TVectArtImageLayer(Layer);
        RotatedBounds := TRectF.Create(ImageLayer.Points[0],
          ImageLayer.Points[0]);
        for RotationHandleIndex := 1 to High(ImageLayer.Points) do
        begin
          RotatedBounds.Left := Min(RotatedBounds.Left,
            ImageLayer.Points[RotationHandleIndex].X);
          RotatedBounds.Top := Min(RotatedBounds.Top,
            ImageLayer.Points[RotationHandleIndex].Y);
          RotatedBounds.Right := Max(RotatedBounds.Right,
            ImageLayer.Points[RotationHandleIndex].X);
          RotatedBounds.Bottom := Max(RotatedBounds.Bottom,
            ImageLayer.Points[RotationHandleIndex].Y);
        end;
      end;
      LayerRect := Rect(ToScreenX(RotatedBounds.Left),
        ToScreenY(RotatedBounds.Top), ToScreenX(RotatedBounds.Right),
        ToScreenY(RotatedBounds.Bottom));
      if LayerRect.Width = 0 then
        Inc(LayerRect.Right);
      if LayerRect.Height = 0 then
        Inc(LayerRect.Bottom);
      if FDocument.IsLayerSelected(I) then
      begin
        SelectionLocked := SelectionLocked or Layer.Locked;
        if SelectionLayerRect.IsEmpty then
          SelectionLayerRect := LayerRect
        else
          SelectionLayerRect := Rect(
            Min(SelectionLayerRect.Left, LayerRect.Left),
            Min(SelectionLayerRect.Top, LayerRect.Top),
            Max(SelectionLayerRect.Right, LayerRect.Right),
            Max(SelectionLayerRect.Bottom, LayerRect.Bottom));
      end;
    end;
  if (SelectionLayerRect.Width > 0) and (SelectionLayerRect.Height > 0) and
    not EditingTextPath then
  begin
    if (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is
        TScreenLayoutTextPathLayer) then
    begin
      SelectionGeometry := BuildSelectionGeometry(SelectionLayerRect,
        SelectionFrameOffsetPixels);
      SelectionGeometry.Handles[vshTop] := TRect.Empty;
      SelectionGeometry.Handles[vshRight] := TRect.Empty;
      SelectionGeometry.Handles[vshBottom] := TRect.Empty;
      SelectionGeometry.Handles[vshLeft] := TRect.Empty;
    end
    else if (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) then
    begin
      PathLayer := TVectArtPathLayer(FDocument[FDocument.SelectedIndex]);
      PathVertices := PathLayer.Vertices;
      if not PathLayer.Closed and
        ScreenLayoutPathIsStraightLine(PathVertices) then
        SelectionGeometry := BuildLineSelectionGeometry(
          Point(ToScreenX(PathVertices[0].Position.X),
            ToScreenY(PathVertices[0].Position.Y)),
          Point(ToScreenX(PathVertices[1].Position.X),
            ToScreenY(PathVertices[1].Position.Y)))
      else
        SelectionGeometry := BuildPathSelectionGeometry(SelectionLayerRect,
          SelectionFrameOffsetPixels);
    end
    else if (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is TScreenLayoutShapeLayer) then
      SelectionGeometry := BuildPathSelectionGeometry(SelectionLayerRect,
        SelectionFrameOffsetPixels)
    else if (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is TVectArtImageLayer) then
    begin
      ImageLayer := TVectArtImageLayer(FDocument[FDocument.SelectedIndex]);
      for I := 0 to High(ScreenQuad) do
        ScreenQuad[I] := Point(ToScreenX(ImageLayer.Points[I].X),
          ToScreenY(ImageLayer.Points[I].Y));
      SelectionGeometry := BuildRotatedSelectionGeometry(ScreenQuad,
        SelectionFrameOffsetPixels);
    end
    else if not FInteraction.AxisAlignedSelection and
      (FDocument.SelectionCount = 1) and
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
      SelectionGeometry := BuildRotatedSelectionGeometry(ScreenQuad,
        SelectionFrameOffsetPixels);
    end
    else if not FInteraction.AxisAlignedSelection and
      (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) then
    begin
      ArcLayer := TScreenLayoutArcLayer(FDocument[FDocument.SelectedIndex]);
      LogicalQuad := RectangleCorners(ArcLayer.Bounds,
        ArcLayer.RotationDegrees);
      for I := 0 to High(ScreenQuad) do
        ScreenQuad[I] := Point(ToScreenX(LogicalQuad[I].X),
          ToScreenY(LogicalQuad[I].Y));
      SelectionGeometry := BuildRotatedSelectionGeometry(ScreenQuad,
        SelectionFrameOffsetPixels);
    end
    else if not FInteraction.AxisAlignedSelection and
      (FDocument.SelectionCount = 1) and
      (FDocument.SelectedIndex > 0) and
      (FDocument[FDocument.SelectedIndex] is TVectArtRectangleLayer) then
    begin
      RectangleLayer := TVectArtRectangleLayer(
        FDocument[FDocument.SelectedIndex]);
      LogicalQuad := RectangleCorners(RectangleLayer.Bounds,
        RectangleLayer.RotationDegrees);
      for I := 0 to High(ScreenQuad) do
        ScreenQuad[I] := Point(ToScreenX(LogicalQuad[I].X),
          ToScreenY(LogicalQuad[I].Y));
      SelectionGeometry := BuildRotatedSelectionGeometry(ScreenQuad,
        SelectionFrameOffsetPixels);
    end
    else
      SelectionGeometry := BuildSelectionGeometry(SelectionLayerRect,
        SelectionFrameOffsetPixels);
    FTransformInteraction.Configure(FDocument, EditHistory, FEditorState, FCanvasBounds, FZoom);
    if FTransformInteraction.Active or FTransformInteraction.HasTransformedSelection then
      FTransformInteraction.Geometry(SelectionGeometry);
    if SelectionGeometry.DrawFrame then
      DrawOverlayPolyline(Canvas, SelectionGeometry.FramePoints);
    if not SelectionLocked then
    begin
      for Handle := vshTopLeft to vshLeft do
        if not SelectionGeometry.Handles[Handle].IsEmpty then
          DrawOverlayHandleRect(Canvas,
            SelectionGeometry.Handles[Handle]);
      if (FDocument.SelectionCount = 1) and
        ((FDocument[FDocument.SelectedIndex] is TScreenLayoutGroupLayer) or
         (FDocument[FDocument.SelectedIndex] is TScreenLayoutRectangleLineLayer) or
         (FDocument[FDocument.SelectedIndex] is TVectArtRectangleLayer) or
         (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) or
         (FDocument[FDocument.SelectedIndex] is TVectArtImageLayer) or
         (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) or
         (FDocument[FDocument.SelectedIndex] is
           TScreenLayoutShapeLayer)) and
        not FInteraction.AxisAlignedSelection then
      begin
        if FInteraction.RotationSnapped then
          DrawOverlayLine(Canvas, SelectionGeometry.RotationStem[0],
            SelectionGeometry.RotationStem[1], COLOR_SNAP, psDot)
        else
          DrawOverlayLine(Canvas, SelectionGeometry.RotationStem[0],
            SelectionGeometry.RotationStem[1]);
        DrawOverlayHandleEllipse(Canvas,
          SelectionGeometry.PrimaryRotationHandle, clWhite,
          COLOR_ROTATION_MARK);
        BuildRotationMarkPoints(SelectionGeometry.PrimaryRotationHandle,
          RotationArcPoints, RotationArrowPoints);
        if FInteraction.CanResetSelectedRotation then
          RotationMarkColor := COLOR_ROTATION_MARK
        else
          RotationMarkColor := COLOR_ROTATION_BAKED_MARK;
        DrawOverlayPolyline(Canvas, RotationArcPoints,
          RotationMarkColor, psSolid, 1, 1);
        DrawOverlayHandlePolygon(Canvas, RotationArrowPoints,
          RotationMarkColor, RotationMarkColor, 1, 1);
      end;
      if FInteraction.SelectedTextPathCharacterGeometry(
        CharacterGeometry) then
      begin
        DrawOverlayPolyline(Canvas, CharacterGeometry.FramePoints,
          TColor($0048A8F8));
        for Handle := vshTopLeft to vshLeft do
          if not CharacterGeometry.Handles[Handle].IsEmpty then
            DrawOverlayHandleRect(Canvas,
              CharacterGeometry.Handles[Handle], clWhite,
              TColor($0048A8F8));
      end;
      CornerHandles := FInteraction.RoundedRectangleCornerHandles;
      for CornerHandle in CornerHandles do
      begin
        if CornerHandle.Selected then
          DrawOverlayHandleEllipse(Canvas, CornerHandle.Bounds,
            TColor($0048A8F8), COLOR_SELECTION)
        else
          DrawOverlayHandleEllipse(Canvas, CornerHandle.Bounds,
            clWhite, COLOR_SELECTION);
      end;
      if FInteraction.RoundedRectangleRadiusHandle(RadiusHandleRect) then
      begin
        RadiusHandlePoints := BuildDiamondPoints(RadiusHandleRect);
        DrawOverlayHandlePolygon(Canvas, RadiusHandlePoints,
          TColor($0048A8F8), COLOR_SELECTION);
      end;
      if FInteraction.SelectedArcAngleHandles(ArcHandles) then
      begin
        DrawOverlayHandleEllipse(Canvas, ArcHandles.StartHandle,
          TColor($0060C060), COLOR_SELECTION);
        DrawOverlayHandleEllipse(Canvas, ArcHandles.EndHandle,
          TColor($0048A8F8), COLOR_SELECTION);
      end;
      if not FTextEditing and
        FInteraction.SelectedTextSpacingHandles(TextSpacingHandles) then
      begin
        TextIndividualHandles :=
          FInteraction.SelectedTextIndividualSpacingHandles;
        for TextIndividualHandle in TextIndividualHandles do
          DrawBidirectionalArrow(Canvas, TextIndividualHandle.LineStart,
            TextIndividualHandle.LineEnd);
        DrawBidirectionalArrow(Canvas, TextSpacingHandles.LetterLineStart,
          TextSpacingHandles.LetterLineEnd);
        if TextSpacingHandles.HasLineSpacing then
          DrawBidirectionalArrow(Canvas, TextSpacingHandles.LineLineStart,
            TextSpacingHandles.LineLineEnd);
        if FInteraction.TextSpacingDragValue(TextSpacingIsLetter,
          TextSpacingRatio) then
        begin
          Canvas.Brush.Style := bsClear;
          Canvas.Font.Color := clWhite;
          if TextSpacingIsLetter then
            Canvas.TextOut(TextSpacingHandles.LetterHandle.Right + 4,
              TextSpacingHandles.LetterHandle.Top - 2,
              Format('字間 %.0f%%', [TextSpacingRatio * 100]))
          else
            Canvas.TextOut(TextSpacingHandles.LineHandle.Right + 4,
              TextSpacingHandles.LineHandle.Top - 2,
              Format('行間 %.0f%%', [TextSpacingRatio * 100]));
          Canvas.Brush.Style := bsSolid;
        end;
        if FInteraction.IndividualTextSpacingDragValue(
          TextIndividualGapIndex, TextSpacingRatio) and
          (TextIndividualGapIndex >= 0) and
          (TextIndividualGapIndex < Length(TextIndividualHandles)) then
        begin
          Canvas.Brush.Style := bsClear;
          Canvas.Font.Color := clWhite;
          Canvas.TextOut(
            TextIndividualHandles[TextIndividualGapIndex].HitRect.Right + 4,
            TextIndividualHandles[TextIndividualGapIndex].HitRect.Top - 2,
            Format('個別字間 %.0f%%', [TextSpacingRatio * 100]));
          Canvas.Brush.Style := bsSolid;
        end;
      end;
    end;
  end;
  if (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is
      TScreenLayoutTextPathLayer) then
  begin
    PathGuidePoints := FInteraction.SelectedPathPoints;
    if Length(PathGuidePoints) > 1 then
    begin
      DrawOverlayPolyline(Canvas, PathGuidePoints,
        COLOR_SELECTION, psDot);
    end;
  end;
  PathVertexRects := FInteraction.SelectedPathVertexRects;
  for I := 0 to High(PathVertexRects) do
  begin
    DrawOverlayHandleRect(Canvas, PathVertexRects[I],
      TColor($00F0C060), COLOR_SELECTION);
  end;
  PathWidthHandles := FInteraction.SelectedPathWidthHandles;
  for PathWidthHandle in PathWidthHandles do
  begin
    DrawOverlayLine(Canvas, PathWidthHandle.LeftPoint,
      PathWidthHandle.RightPoint, COLOR_SELECTION, psDot);
    DrawOverlayHandleRect(Canvas, PathWidthHandle.CenterRect,
      TColor($0060D0A0), COLOR_SELECTION);
    DrawOverlayHandleRect(Canvas, PathWidthHandle.LeftRect,
      TColor($00E0A060), COLOR_SELECTION);
    DrawOverlayHandleRect(Canvas, PathWidthHandle.RightRect,
      TColor($00E0A060), COLOR_SELECTION);
  end;
  ShapeVertexRects := FInteraction.SelectedShapeVertexRects;
  for I := 0 to High(ShapeVertexRects) do
  begin
    DrawOverlayHandleRect(Canvas, ShapeVertexRects[I],
      TColor($00F0C060), COLOR_SELECTION);
  end;
  if FInteraction.SelectedShapeVertexRect(SelectedShapeVertexRect) then
  begin
    DrawOverlayHandleRect(Canvas, SelectedShapeVertexRect);
  end;
  if FInteraction.SelectedShapeBezierHandles(BezierHandles) then
  begin
    SetLength(ShapeKindIconPoints, 2);
    ShapeKindIconPoints[0] := BezierHandles.IncomingPoint;
    ShapeKindIconPoints[1] := BezierHandles.OutgoingPoint;
    DrawOverlayPolyline(Canvas, ShapeKindIconPoints,
      COLOR_SELECTION, psDot);
    DrawOverlayHandleRect(Canvas, BezierHandles.IncomingRect);
    DrawOverlayHandleRect(Canvas, BezierHandles.OutgoingRect);
  end;
  ShapeKindButtons := FInteraction.SelectedShapeVertexKindButtons;
  for I := 0 to High(ShapeKindButtons) do
  begin
    if ShapeKindButtons[I].Selected then
      DrawOverlayHandleRect(Canvas, ShapeKindButtons[I].Bounds,
        TColor($00F0C060), COLOR_SELECTION)
    else
      DrawOverlayHandleRect(Canvas, ShapeKindButtons[I].Bounds);
    ShapeKindIconPoints := BuildVertexKindIconPoints(
      ShapeKindButtons[I].Bounds, ShapeKindButtons[I].Kind);
    DrawOverlayPolyline(Canvas, ShapeKindIconPoints);
  end;
  if FInteraction.RangeSelecting then
  begin
    RangeRect := FInteraction.RangeSelectionRect;
    DrawOverlayFrameRect(Canvas, RangeRect);
  end;
  DrawPremultipliedBitmap(Canvas, FCanvasBounds, FPlacementPreview.Bitmap);
  CreationRect := FShapeCreation.PreviewRect;
  if not CreationRect.IsEmpty then
  begin
    if FPlacementPreview.Bitmap.Width > 0 then
      DrawOverlayFrameRect(Canvas, CreationRect, clBlack, psDot)
    else if (FEditorState <> nil) and
      (FEditorState.CurrentTool = vetArcShape) then
    begin
      DrawOverlayPie(Canvas, CreationRect,
        Point(CreationRect.Right,
          (CreationRect.Top + CreationRect.Bottom) div 2),
        Point(CreationRect.Left,
          (CreationRect.Top + CreationRect.Bottom) div 2),
        COLOR_SELECTION);
    end
    else if (FEditorState <> nil) and
      (FEditorState.CurrentTool = vetArc) then
      Canvas.Brush.Style := bsClear
    else if (FEditorState <> nil) and
      (FEditorState.CurrentTool = vetRectangleLine) then
    begin
      DrawOverlayFrameRect(Canvas, CreationRect,
        FEditorState.LineStrokeColor, psSolid,
        Max(Round(FEditorState.LineStrokeWidth * FZoom), 1) + 2,
        Max(Round(FEditorState.LineStrokeWidth * FZoom), 1));
    end
    else if (FEditorState <> nil) and
      (FEditorState.CurrentTool in [vetEllipseLine, vetEllipse]) then
    begin
      if FEditorState.CurrentTool = vetEllipseLine then
        DrawOverlayEllipse(Canvas, CreationRect,
          FEditorState.LineStrokeColor,
          Max(Round(FEditorState.LineStrokeWidth * FZoom), 1) + 2,
          Max(Round(FEditorState.LineStrokeWidth * FZoom), 1))
      else
        DrawOverlayEllipse(Canvas, CreationRect);
    end
    else if (FEditorState <> nil) and
      (FEditorState.CurrentTool in [vetRoundedRectangleLine,
        vetRoundedRectangle]) then
    begin
      PreviewRadius := Round(Min(CreationRect.Width,
        CreationRect.Height) * 0.2);
      if FEditorState.CurrentTool = vetRoundedRectangleLine then
        DrawOverlayRoundRect(Canvas, CreationRect, PreviewRadius,
          FEditorState.LineStrokeColor,
          Max(Round(FEditorState.LineStrokeWidth * FZoom), 1) + 2,
          Max(Round(FEditorState.LineStrokeWidth * FZoom), 1))
      else
        DrawOverlayRoundRect(Canvas, CreationRect, PreviewRadius);
    end
    else
    begin
      DrawOverlayFrameRect(Canvas, CreationRect);
    end;
  end;
  if (FPlacementPreview.Bitmap.Width = 0) and FShapeCreation.PreviewArc(ArcPreview) then
  begin
    DrawOverlayPolyline(Canvas, ArcPreview,
      FEditorState.LineStrokeColor, psSolid,
      Max(Round(FEditorState.LineStrokeWidth * FZoom), 1) + 2,
      Max(Round(FEditorState.LineStrokeWidth * FZoom), 1));
  end;
  if FShapeCreation.PreviewLine(LineStart, LineEnd) then
    DrawStyledPreviewLine(Canvas, LineStart, LineEnd,
      FEditorState.LineStrokeColor, FEditorState.LineStrokeWidth * FZoom,
      FEditorState.LineMifStrokeStyle, FEditorState.LineCap);
  if FShapeCreation.PreviewPath(PathPreview) then
  begin
    PathWidthScales := FShapeCreation.PreviewWidthScales;
    if Length(PathWidthScales) = Length(PathPreview) then
      DrawVariableWidthPreview(Canvas, PathPreview, PathWidthScales,
        FEditorState.LineStrokeColor,
        FEditorState.LineStrokeWidth * FZoom)
    else if (FEditorState <> nil) and
      (FEditorState.CurrentTool in [vetFreehand, vetPath]) then
      DrawOverlayPolyline(Canvas, PathPreview,
        FEditorState.LineStrokeColor, psSolid,
        Max(Round(FEditorState.LineStrokeWidth * FZoom), 1) + 2,
        Max(Round(FEditorState.LineStrokeWidth * FZoom), 1))
    else
      DrawOverlayPolyline(Canvas, PathPreview);
  end;
  DrawSnapGuides(Canvas);
  FFilterInteraction.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  FFilterInteraction.Draw(Canvas);
  FGradientInteraction.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  FGradientInteraction.Draw(Canvas);
  FTextureInteraction.Configure(FDocument, EditHistory, FEditorState, FCanvasBounds, FZoom);
  FTextureInteraction.Draw(Canvas);
  DrawTextEditingOverlay(Canvas);
  if StrokeWidthCursorVisible then
    DrawStrokeWidthCursor(Canvas, FPointerPosition,
      StrokeWidthCursorDiameter,
      Max(MulDiv(4, CurrentPPI, 96), 2));
end;

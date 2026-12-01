// VCLのマウス入力を、作成ツール、直接編集、共通編集操作へ振り分ける。
procedure TVectArtCanvasControl.MouseDown(Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
var
  GroupChild: TVectArtLayer;
  GroupChildBounds: TRectF;
  GroupChildRect: TRect;
  Handle: TVectArtSelectionHandle;
  LayerIndex: Integer;
  LogicalPoint: TPointF;
  OpenGroupBounds: TRectF;
  SelectionGeometry: TVectArtSelectionGeometry;
  TextLayerIndex: Integer;
  VertexCaptureNeeded: Boolean;
  LogicalPointValid: Boolean;
begin
  FPointerPosition := Point(X, Y);
  FPointerInside := PtInRect(ClientRect, FPointerPosition);
  FShapeCreation.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  if (Button = mbRight) and (FEditorState <> nil) and
    (FEditorState.CurrentTool in [vetPath, vetShape, vetTextPath]) and
    FShapeCreation.Active then
  begin
    if not FShapeCreation.FinishPath(
      FEditorState.CurrentTool = vetShape) then
      FShapeCreation.CancelPath;
    BeginCreatedTextPathEdit;
    Invalidate;
    Exit;
  end;
  CalculateCanvasBounds;
  // ペン系ツールでも頂点上だけは削除を優先し、未命中は通常のオブジェクトメニュー判定へ渡す。
  if (Button = mbRight) and (FEditorState <> nil) and
    (FEditorState.CurrentTool in [vetLine, vetPath, vetShape, vetTextPath]) then
  begin
    CalculateCanvasBounds;
    ConfigureInteraction;
    if FInteraction.MouseDownSelectedVertex(Button, Shift, X, Y,
      VertexCaptureNeeded) then
    begin
      Invalidate;
      Exit;
    end;
  end;
  FTextureInteraction.Configure(FDocument, EditHistory, FEditorState, FCanvasBounds, FZoom);
  if FTextureInteraction.MouseDown(Button, X, Y) then
  begin
    if CanFocus then SetFocus;
    MouseCapture := True;
    Cursor := crSizeAll;
    Invalidate;
    Exit;
  end;
  FGradientInteraction.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  if FGradientInteraction.MouseDown(Button, X, Y) then
  begin
    if CanFocus then
      SetFocus;
    if Button = mbLeft then
      MouseCapture := True;
    Cursor := FGradientInteraction.CursorAt(X, Y);
    Invalidate;
    Exit;
  end;
  if Button = mbRight then
  begin
    CalculateCanvasBounds;
    ConfigureInteraction;
    if FInteraction.MouseDown(Button, Shift, X, Y) then
    begin
      Invalidate;
      Exit;
    end;
    if (FEditorState <> nil) and
      not (FEditorState.CurrentTool in
        [vetSelect, vetLine, vetPath, vetShape, vetTextPath]) then Exit;
    LogicalPointValid := TryClientPointToLogical(Point(X, Y), LogicalPoint);
    LayerIndex := FInteraction.LayerAt(X, Y);
    if SelectScreenLayoutContextMenuTarget(FDocument, FEditorState,
      LayerIndex, LogicalPoint, LogicalPointValid) and
      Assigned(FOnObjectContextMenu) then
    begin
      FOnObjectContextMenu(Self, ClientToScreen(Point(X, Y)),
        FInteraction.LayersAt(X, Y));
      Invalidate;
      Exit;
    end;
    inherited MouseDown(Button, Shift, X, Y);
    Exit;
  end;
  if Button = mbMiddle then
  begin
    FPanning := True;
    FPanStartMouse := Point(X, Y);
    FPanStartOffset := FPanOffset;
    MouseCapture := True;
    Cursor := crSizeAll;
    Exit;
  end;
  if (Button = mbLeft) and (FDocument <> nil) then
  begin
    CalculateCanvasBounds;
    FFilterInteraction.Configure(FDocument, EditHistory, FEditorState,
      FCanvasBounds, FZoom);
    if FFilterInteraction.MouseDown(X, Y) then
    begin
      if CanFocus then
        SetFocus;
      MouseCapture := True;
      Cursor := FFilterInteraction.CursorAt(X, Y);
      Exit;
    end;
    ConfigureInteraction;
    LayerIndex := FInteraction.LayerAt(X, Y);
    if (LayerIndex > 0) and (FEditorState <> nil) and
      (FEditorState.SelectedFilter <> nil) then
      FEditorState.SelectFilter(nil, nil);
    if FTextEditing then
    begin
      CalculateCanvasBounds;
      ConfigureInteraction;
      if (FTextLayerIndex < 0) and (FEditorState <> nil) and
        (FEditorState.OpenGroup <> nil) and
        TryClientPointToLogical(Point(X, Y), LogicalPoint) and
        (HitTestGroupChild(FEditorState.OpenGroup, LogicalPoint) = FTextLayer) then
      begin
        SetTextCaretFromClientPoint(X, Y, ssShift in Shift);
        Exit;
      end;
      TextLayerIndex := FInteraction.LayerAt(X, Y);
      if (FTextLayerIndex > 0) and (TextLayerIndex = FTextLayerIndex) then
      begin
        SetTextCaretFromClientPoint(X, Y, ssShift in Shift);
        Exit;
      end;
      FinishTextEditAndSelect(False);
    end;
    if CanFocus then
      SetFocus;
    CalculateCanvasBounds;
    ConfigureInteraction;
    FTransformInteraction.Configure(FDocument, EditHistory, FEditorState, FCanvasBounds, FZoom);
    if FTransformInteraction.HasTransformedSelection and
      FInteraction.MouseDownSelectedVertex(Button, Shift, X, Y, VertexCaptureNeeded) then
    begin
      if VertexCaptureNeeded then MouseCapture := True;
      Cursor := crCross;
      Invalidate;
      Exit;
    end;
    if FTransformInteraction.MouseDown(Shift, X, Y) then
    begin
      EndMovePreview;
      MouseCapture := True;
      Cursor := crCross;
      Invalidate;
      Exit;
    end;
    // Creation tools take precedence over existing layer frames and open
    // group hit-testing. Only an explicit vertex/control-point hit keeps
    // the structural editing behavior of line, path, and shape tools.
    if (FEditorState <> nil) and
      (FEditorState.CurrentTool in [vetLine, vetPath, vetShape,
        vetTextPath]) and
      FInteraction.MouseDownSelectedVertex(Button, Shift, X, Y,
        VertexCaptureNeeded) then
    begin
      SyncSelectedPathVertexMode;
      if VertexCaptureNeeded then
        MouseCapture := True;
      Cursor := FInteraction.CursorAt(X, Y);
      Invalidate;
      Exit;
    end;
    FShapeCreation.Configure(FDocument, EditHistory, FEditorState,
      FCanvasBounds, FZoom);
    FShapeCreation.SetInputPressure(FPenPressure,
      FPenPointerActive and FPenPressureAvailable);
    if FShapeCreation.MouseDown(Button, Shift, X, Y) then
    begin
      BeginCreatedTextPathEdit;
      if FTextEditing and (ssDouble in Shift) then
        FSkipTextDblClick := True;
      if (FEditorState <> nil) and
        not (FEditorState.CurrentTool in [vetPath, vetShape,
          vetTextPath]) then
        MouseCapture := True;
      if FTextEditing then
        Cursor := crIBeam
      else if (FEditorState <> nil) and
        (FEditorState.CurrentTool = vetFreehand) then
        Cursor := crNone
      else
        Cursor := crCross;
      Invalidate;
      Exit;
    end;
    if (FEditorState <> nil) and (FEditorState.OpenGroup <> nil) and
      (FEditorState.OpenGroupChild <> nil) and
      OpenGroupSelectionEditable(FEditorState) and
      TryGetOpenGroupSelectionBounds(FEditorState, GroupChildBounds) then
    begin
      GroupChildRect := Rect(ToScreenX(GroupChildBounds.Left),
        ToScreenY(GroupChildBounds.Top), ToScreenX(GroupChildBounds.Right),
        ToScreenY(GroupChildBounds.Bottom));
      SelectionGeometry := BuildSelectionGeometry(GroupChildRect,
        SelectionFrameOffset(0, FZoom));
      if HitTestRotationHandle(Point(X, Y), SelectionGeometry) then
      begin
        FGroupDrag.BeginRotate(FDocument,
          FEditorState.GetOpenGroupChildren, GroupChildBounds.CenterPoint,
          RadToDeg(ArcTan2(Y - ToScreenY(GroupChildBounds.CenterPoint.Y),
            X - ToScreenX(GroupChildBounds.CenterPoint.X))));
        MouseCapture := True;
        Cursor := RotationHandleCursor;
        Exit;
      end;
      Handle := HitTestSelectionHandle(Point(X, Y), SelectionGeometry);
      if Handle <> vshNone then
      begin
        FGroupDrag.BeginResize(FDocument,
          FEditorState.GetOpenGroupChildren, Point(X, Y), Handle,
          GroupChildBounds);
        MouseCapture := True;
        Cursor := SelectionHandleCursor(Handle);
        Exit;
      end;
    end;
    if (FEditorState <> nil) and (FEditorState.OpenGroup <> nil) then
      if not TryClientPointToLogical(Point(X, Y), LogicalPoint) or
        not TryGetScreenLayoutLayerBounds(FEditorState.OpenGroup,
          OpenGroupBounds) or not OpenGroupBounds.Contains(LogicalPoint) then
        FEditorState.OpenGroup := nil;
    if (FEditorState <> nil) and (FEditorState.OpenGroup <> nil) and
      (ssDouble in Shift) and
      TryClientPointToLogical(Point(X, Y), LogicalPoint) then
    begin
      GroupChild := HitTestGroupChild(FEditorState.OpenGroup, LogicalPoint);
      if GroupChild is TScreenLayoutGroupLayer then
      begin
        FDocument.SetSelectedLayers([]);
        FEditorState.OpenChildGroup(TScreenLayoutGroupLayer(GroupChild));
        Invalidate;
        Exit;
      end;
    end;
    if (FEditorState <> nil) and (ssDouble in Shift) then
    begin
      LayerIndex := FInteraction.LayerAt(X, Y);
      if (LayerIndex > 0) and
        (FDocument[LayerIndex] is TScreenLayoutGroupLayer) then
      begin
        FDocument.SelectedIndex := LayerIndex;
        if FEditorState.OpenGroup = FDocument[LayerIndex] then
          FEditorState.OpenGroup := nil
        else
          FEditorState.OpenGroup := TScreenLayoutGroupLayer(
            FDocument[LayerIndex]);
        Invalidate;
        Exit;
      end;
    end;
    if (FEditorState <> nil) and (FEditorState.CurrentTool = vetText) and
      (FEditorState.OpenGroup <> nil) and
      TryClientPointToLogical(Point(X, Y), LogicalPoint) then
    begin
      GroupChild := HitTestGroupChild(FEditorState.OpenGroup, LogicalPoint);
      if (GroupChild is TScreenLayoutTextLayer) and not GroupChild.Locked then
      begin
        FEditorState.OpenGroupChild := GroupChild;
        BeginExistingTextLayerEdit(TScreenLayoutTextLayer(GroupChild), -1);
        SetTextCaretFromClientPoint(X, Y, ssShift in Shift);
        Cursor := crIBeam;
        Invalidate;
        Exit;
      end;
    end;
    if (FEditorState <> nil) and (FEditorState.OpenGroup <> nil) and
      TryClientPointToLogical(Point(X, Y), LogicalPoint) then
    begin
      GroupChild := HitTestGroupChild(FEditorState.OpenGroup,
        LogicalPoint);
      FDocument.SetSelectedLayers([]);
      if ssCtrl in Shift then
      begin
        if GroupChild <> nil then
          FEditorState.ToggleOpenGroupChild(GroupChild);
        Invalidate;
        Exit;
      end;
      if (GroupChild <> nil) and
        not FEditorState.IsOpenGroupChildSelected(GroupChild) then
        FEditorState.OpenGroupChild := GroupChild
      else if GroupChild = nil then
        FEditorState.OpenGroupChild := nil;
      if (GroupChild <> nil) and OpenGroupSelectionEditable(FEditorState) then
      begin
        FGroupDrag.BeginMove(FDocument,
          FEditorState.GetOpenGroupChildren, Point(X, Y));
        MouseCapture := True;
        Cursor := crSizeAll;
      end;
      Invalidate;
      Exit;
    end;
    if (FEditorState <> nil) and
      (FEditorState.CurrentTool = vetText) then
    begin
      if not PtInRect(FCanvasBounds, Point(X, Y)) then
        Exit;
      ConfigureInteraction;
      TextLayerIndex := FInteraction.LayerAt(X, Y);
      if (TextLayerIndex > 0) and
        (FDocument[TextLayerIndex] is TScreenLayoutTextLayer) then
      begin
        BeginExistingTextEdit(TextLayerIndex);
        SetTextCaretFromClientPoint(X, Y, ssShift in Shift);
        Cursor := crIBeam;
        Invalidate;
        Exit;
      end;
      FTextDragActive := True;
      FTextDragStart := Point(X, Y);
      FTextDragCurrent := FTextDragStart;
      MouseCapture := True;
      Cursor := crIBeam;
      Invalidate;
      Exit;
    end;
    if (FEditorState <> nil) and
      (FEditorState.CurrentTool in [vetRectangleLine, vetRectangle,
        vetRoundedRectangleLine, vetRoundedRectangle,
        vetEllipseLine, vetEllipse, vetArc, vetArcShape, vetLine,
        vetFreehand, vetPath, vetShape, vetText, vetTextPath]) then
    begin
      if FEditorState.CurrentTool = vetText then
        Cursor := crIBeam
      else
        Cursor := crCross;
      Exit;
    end;
    ConfigureInteraction;
    if FInteraction.MouseDown(Button, Shift, X, Y) then
    begin
      EndMovePreview;
      MouseCapture := True;
      Cursor := FInteraction.CursorAt(X, Y);
    end;
    Invalidate;
    Exit;
  end;
  // 左ドラッグは将来の範囲選択用として、この段階では開始しない。
  inherited MouseDown(Button, Shift, X, Y);
end;

procedure TVectArtCanvasControl.MouseMove(Shift: TShiftState;
  X, Y: Integer);
var
  Angle: Single;
  GroupChildBounds: TRectF;
  GroupChildRect: TRect;
  Handle: TVectArtSelectionHandle;
  SelectionGeometry: TVectArtSelectionGeometry;
begin
  FPointerPosition := Point(X, Y);
  FPointerInside := PtInRect(ClientRect, FPointerPosition);
  if FTransformInteraction.Active and FTransformInteraction.Moving and
    not FRenderCache.MoveAttempted then
    BeginMovePreview;
  if FTransformInteraction.MouseMove(Shift, X, Y) then
  begin
    Cursor := crCross; Invalidate; Exit;
  end;
  CalculateCanvasBounds;
  FTextureInteraction.Configure(FDocument, EditHistory, FEditorState, FCanvasBounds, FZoom);
  if FTextureInteraction.MouseMove(Shift, X, Y) then
  begin
    Cursor := crSizeAll;
    Invalidate;
    Exit;
  end;
  FGradientInteraction.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  if FGradientInteraction.MouseMove(Shift, X, Y) then
  begin
    Cursor := FGradientInteraction.CursorAt(X, Y);
    Invalidate;
    Exit;
  end;
  FFilterInteraction.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  if FFilterInteraction.MouseMove(X, Y) then
  begin
    Cursor := FFilterInteraction.CursorAt(X, Y);
    Invalidate;
    Exit;
  end;
  if FGroupDrag.UpdateMoveOrResize(Shift, X, Y, FZoom) then
  begin
    if FGroupDrag.Mode = slgdmMove then
      Cursor := crSizeAll
    else
      Cursor := SelectionHandleCursor(FGroupDrag.ResizeHandle);
    Invalidate;
    Exit;
  end;
  if FGroupDrag.Mode = slgdmRotate then
  begin
    Angle := RadToDeg(ArcTan2(
      Y - ToScreenY(FGroupDrag.RotationCenter.Y),
      X - ToScreenX(FGroupDrag.RotationCenter.X)));
    FGroupDrag.UpdateRotation(Angle, Shift);
    Cursor := RotationHandleCursor;
    Invalidate;
    Exit;
  end;
  if FTextDragActive then
  begin
    FTextDragCurrent := Point(X, Y);
    Cursor := crIBeam;
    Invalidate;
    Exit;
  end;
  if FPanning then
  begin
    if not (ssMiddle in Shift) then
    begin
      EndPan;
      Exit;
    end;
    FPanOffset.X := FPanStartOffset.X + X - FPanStartMouse.X;
    FPanOffset.Y := FPanStartOffset.Y + Y - FPanStartMouse.Y;
    CalculateCanvasBounds;
    Invalidate;
    Exit;
  end;
  CalculateCanvasBounds;
  if (FEditorState <> nil) and (FEditorState.OpenGroupChild <> nil) and
    OpenGroupSelectionEditable(FEditorState) and
    TryGetOpenGroupSelectionBounds(FEditorState, GroupChildBounds) then
  begin
    GroupChildRect := Rect(ToScreenX(GroupChildBounds.Left),
      ToScreenY(GroupChildBounds.Top), ToScreenX(GroupChildBounds.Right),
      ToScreenY(GroupChildBounds.Bottom));
    SelectionGeometry := BuildSelectionGeometry(GroupChildRect,
      SelectionFrameOffset(0, FZoom));
    if HitTestRotationHandle(Point(X, Y), SelectionGeometry) then
    begin
      Cursor := RotationHandleCursor;
      Exit;
    end;
    Handle := HitTestSelectionHandle(Point(X, Y), SelectionGeometry);
    if Handle <> vshNone then
    begin
      Cursor := SelectionHandleCursor(Handle);
      Exit;
    end;
  end;
  ConfigureInteraction;
  if FInteraction.Dragging and FInteraction.Moving and
    not FRenderCache.MoveAttempted then
    BeginMovePreview;
  if FInteraction.Dragging and FInteraction.MouseMove(Shift, X, Y) then
  begin
    if not FInteraction.Dragging then
    begin
      MouseCapture := False;
      EndMovePreview;
    end;
    Cursor := FInteraction.CursorAt(X, Y);
    Invalidate;
    Exit;
  end;
  FShapeCreation.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  FShapeCreation.SetInputPressure(FPenPressure,
    FPenPointerActive and FPenPressureAvailable);
  if FShapeCreation.MouseMove(Shift, X, Y) then
  begin
    if not FShapeCreation.Active then
      MouseCapture := False;
    if (FEditorState <> nil) and
      (FEditorState.CurrentTool = vetFreehand) then
      Cursor := crNone
    else
      Cursor := crCross;
    Invalidate;
    Exit;
  end;
  if (FEditorState <> nil) and
    (FEditorState.CurrentTool = vetPath) then
  begin
    Cursor := FInteraction.CursorAt(X, Y);
    if Cursor <> crDefault then
      Exit;
  end;
  if (FEditorState <> nil) and
    (FEditorState.CurrentTool in [vetRectangleLine, vetRectangle,
      vetRoundedRectangleLine, vetRoundedRectangle,
      vetEllipseLine, vetEllipse, vetArc, vetArcShape, vetLine,
      vetFreehand, vetPath, vetShape, vetText, vetTextPath]) then
  begin
    if FEditorState.CurrentTool = vetText then
      Cursor := crIBeam
    else if FEditorState.CurrentTool = vetFreehand then
      Cursor := crNone
    else
      Cursor := crCross;
    Invalidate;
    Exit;
  end;
  ConfigureInteraction;
  if FInteraction.MouseMove(Shift, X, Y) then
  begin
    if not FInteraction.Dragging then
      MouseCapture := False;
    Cursor := FInteraction.CursorAt(X, Y);
    Invalidate;
    Exit;
  end;
  Cursor := FInteraction.CursorAt(X, Y);
  inherited MouseMove(Shift, X, Y);
end;

procedure TVectArtCanvasControl.MouseUp(Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
var
  AutoExpandWidth: Boolean;
  Bottom: Single;
  GuideRect: TRect;
  Left: Single;
  Right: Single;
  Top: Single;
begin
  if (Button = mbLeft) and FTransformInteraction.Finish then
  begin
    EndMovePreview;
    MouseCapture := False; Cursor := crDefault; Invalidate; Exit;
  end;
  if Button = mbLeft then
  begin
    CalculateCanvasBounds;
    if FTextureInteraction.MouseUp(X, Y) then
    begin
      MouseCapture := False;
      Cursor := crDefault;
      Invalidate;
      Exit;
    end;
    FGradientInteraction.Configure(FDocument, EditHistory, FEditorState,
      FCanvasBounds, FZoom);
    if FGradientInteraction.MouseUp(X, Y) then
    begin
      MouseCapture := False;
      Cursor := FGradientInteraction.CursorAt(X, Y);
      Invalidate;
      Exit;
    end;
  end;
  if (Button = mbLeft) and FFilterInteraction.MouseUp then
  begin
    MouseCapture := False;
    Cursor := crDefault;
    Invalidate;
    Exit;
  end;
  if (Button = mbLeft) and FGroupDrag.Active then
  begin
    MouseCapture := False;
    FGroupDrag.Finish(EditHistory);
    Cursor := crDefault;
    Invalidate;
    Exit;
  end;
  if (Button = mbLeft) and FTextDragActive then
  begin
    FTextDragActive := False;
    MouseCapture := False;
    FTextDragCurrent := Point(X, Y);
    GuideRect := TRect.Create(Min(FTextDragStart.X, X),
      Min(FTextDragStart.Y, Y), Max(FTextDragStart.X, X),
      Max(FTextDragStart.Y, Y));
    // TRectの正規化やキャンバスとの交差結果ではなく、実際のドラッグ距離でクリック配置を判定する。
    AutoExpandWidth := (Abs(X - FTextDragStart.X) < 4) and
      (Abs(Y - FTextDragStart.Y) < 4);
    if AutoExpandWidth then
      GuideRect := TRect.Create(FTextDragStart.X, FTextDragStart.Y,
        FTextDragStart.X + Round(DEFAULT_TEXT_GUIDE_WIDTH * FZoom),
        FTextDragStart.Y + Round(DEFAULT_TEXT_GUIDE_HEIGHT * FZoom));
    GuideRect.Intersect(FCanvasBounds);
    Left := ScreenToLogicalX(GuideRect.Left, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Width);
    Top := ScreenToLogicalY(GuideRect.Top, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Height);
    Right := ScreenToLogicalX(GuideRect.Right, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Width);
    Bottom := ScreenToLogicalY(GuideRect.Bottom, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Height);
    BeginNewTextEdit(TRectF.Create(Left, Top, Right, Bottom),
      AutoExpandWidth);
    Cursor := crIBeam;
    Invalidate;
    Exit;
  end;
  if (Button = mbMiddle) and FPanning then
  begin
    EndPan;
    Exit;
  end;
  FShapeCreation.Configure(FDocument, EditHistory, FEditorState,
    FCanvasBounds, FZoom);
  FShapeCreation.SetInputPressure(FPenPressure,
    FPenPointerActive and FPenPressureAvailable);
  if FShapeCreation.MouseUp(Button, Shift, X, Y) then
  begin
    FPenPointerActive := False;
    MouseCapture := False;
    if (FEditorState <> nil) and
      (FEditorState.CurrentTool = vetFreehand) then
      Cursor := crNone
    else
      Cursor := crCross;
    Invalidate;
    Exit;
  end;
  if FInteraction.MouseUp(Button) then
  begin
    EndMovePreview;
    MouseCapture := False;
    ConfigureInteraction;
    Cursor := FInteraction.CursorAt(X, Y);
    Invalidate;
    Exit;
  end;
  inherited MouseUp(Button, Shift, X, Y);
end;

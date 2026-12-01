// 属性欄の値を解釈し、選択レイヤーにUndo可能な変更として適用する。
procedure TVectArtObjectPropertiesControl.ApplyArcAngles;
var
  ArcLayer: TScreenLayoutArcLayer;
  ArcShapeLayer: TScreenLayoutEllipseArcShapeLayer;
  EndAngle: Double;
  NewStartAngle: Single;
  NewSweepAngle: Single;
  OldStartAngle: Single;
  OldSweepAngle: Single;
  StartAngle: Double;
  SweepValue: Double;
begin
  if FUpdating or (FDocument = nil) or
    (FDocument.SelectionCount <> 1) or SelectedLayersHaveLock or
    not ((FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) or
      (FDocument[FDocument.SelectedIndex] is
        TScreenLayoutEllipseArcShapeLayer)) then
    Exit;
  if not TryStrToFloat(Trim(FArcStartAngleEdit.Text), StartAngle) or
    not TryStrToFloat(Trim(FArcEndAngleEdit.Text), EndAngle) then
  begin
    RefreshFromDocument;
    Exit;
  end;
  if FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDocument.SelectedIndex]);
    OldStartAngle := ArcLayer.StartAngleDegrees;
    OldSweepAngle := ArcLayer.SweepAngleDegrees;
  end
  else
  begin
    ArcShapeLayer := TScreenLayoutEllipseArcShapeLayer(
      FDocument[FDocument.SelectedIndex]);
    OldStartAngle := ArcShapeLayer.StartAngleDegrees;
    OldSweepAngle := ArcShapeLayer.SweepAngleDegrees;
  end;
  NewStartAngle := NormalizeScreenLayoutEllipseAngleDegrees(StartAngle);
  SweepValue := EndAngle - NewStartAngle;
  if Abs(SweepValue) >= 360.0 then
    NewSweepAngle := 360.0
  else
    NewSweepAngle := NormalizeScreenLayoutEllipseAngleDegrees(SweepValue);
  if SameValue(OldStartAngle, NewStartAngle) and
    SameValue(OldSweepAngle, NewSweepAngle) then
    Exit;
  if FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer then
    FDocument.SetArcAngles(FDocument.SelectedIndex, NewStartAngle,
      NewSweepAngle)
  else
    FDocument.SetEllipseArcShapeAngles(FDocument.SelectedIndex,
      NewStartAngle, NewSweepAngle);
  if FEditHistory <> nil then
    FEditHistory.AddApplied(TScreenLayoutArcAnglesCommand.Create(FDocument,
      FDocument.SelectedIndex, OldStartAngle, OldSweepAngle,
      NewStartAngle, NewSweepAngle));
end;

procedure TVectArtObjectPropertiesControl.ApplyPathLineCap(Sender: TObject);
var
  ArcLayer: TScreenLayoutArcLayer;
  NewValue: TVectArtLineCap;
  OldValue: TVectArtLineCap;
  PathLayer: TVectArtPathLayer;
begin
  if FUpdating or (FDocument = nil) or
    (FDocument.SelectionCount <> 1) or SelectedLayersHaveLock or
    not ((FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) or
      (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer)) or
    not (Sender is TVectArtLineCapButton) then
    Exit;
  if FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDocument.SelectedIndex]);
    OldValue := ArcLayer.LineCap;
  end
  else
  begin
    PathLayer := TVectArtPathLayer(FDocument[FDocument.SelectedIndex]);
    OldValue := PathLayer.LineCap;
  end;
  NewValue := TVectArtLineCapButton(Sender).LineCap;
  if OldValue = NewValue then
    Exit;
  if FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer then
    FDocument.SetArcLineCap(FDocument.SelectedIndex, NewValue)
  else
    FDocument.SetPathLineCap(FDocument.SelectedIndex, NewValue);
  if FEditHistory <> nil then
    FEditHistory.AddApplied(TVectArtPathLineCapCommand.Create(FDocument,
      FDocument.SelectedIndex, OldValue, NewValue));
  if FEditorState <> nil then
    FEditorState.LineCap := NewValue;
end;

procedure TVectArtObjectPropertiesControl.ApplyStrokeColor;
var
  Blue: Integer;
  Command: TVectArtCompoundCommand;
  Green: Integer;
  I: Integer;
  LayerIndex: Integer;
  LayerIndices: TArray<Integer>;
  NewColor: TColor;
  OldColor: TColor;
  Layer: TVectArtLayer;
  OldStyle: TVectArtMifStrokeStyle;
  OldWidth: Single;
  Red: Integer;
  Value: Integer;
begin
  if FUpdating or (FDocument = nil) or
    (FDocument.SelectionCount = 0) or SelectedLayersHaveLock then
    Exit;
  if not TryStrToInt('$' + StringReplace(Trim(FStrokeColorEdit.Text), '#', '', []),
    Value) or (Value < 0) or (Value > $FFFFFF) then
  begin
    RefreshFromDocument;
    Exit;
  end;
  Red := (Value shr 16) and $FF;
  Green := (Value shr 8) and $FF;
  Blue := Value and $FF;
  NewColor := RGB(Red, Green, Blue);
  LayerIndices := GetSelectedStrokeIndices;
  Command := nil;
  if FEditHistory <> nil then
    Command := TVectArtCompoundCommand.Create;
  for I := 0 to High(LayerIndices) do
  begin
    LayerIndex := LayerIndices[I];
    Layer := FDocument[LayerIndex];
    ReadStrokeLayer(Layer, OldColor, OldWidth, OldStyle);
    SetStrokeLayer(FDocument, LayerIndex, NewColor, OldWidth, OldStyle);
    if (Command <> nil) and (OldColor <> NewColor) then
      Command.Add(TVectArtStrokeCommand.Create(FDocument, LayerIndex,
        OldColor, OldWidth, OldStyle, NewColor, OldWidth, OldStyle));
  end;
  if (Command <> nil) and (Command.Count > 0) then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
  if FEditorState <> nil then
    FEditorState.LineStrokeColor := NewColor;
end;

procedure TVectArtObjectPropertiesControl.ApplyMifStrokeStyle(Sender: TObject);
var
  Command: TVectArtCompoundCommand;
  I: Integer;
  LayerIndex: Integer;
  LayerIndices: TArray<Integer>;
  NewStyle: TVectArtMifStrokeStyle;
  OldStyle: TVectArtMifStrokeStyle;
  Color: TColor;
  Layer: TVectArtLayer;
  Width: Single;
begin
  if FUpdating or (FDocument = nil) or (FDocument.SelectionCount = 0) or
    SelectedLayersHaveLock or (FMifStrokeStyleCombo.ItemIndex < 0) then
    Exit;
  if not InRange(FMifStrokeStyleCombo.ItemIndex,
    Ord(Low(TVectArtMifStrokeStyle)), Ord(High(TVectArtMifStrokeStyle))) then
    Exit;
  NewStyle := TVectArtMifStrokeStyle(FMifStrokeStyleCombo.ItemIndex);
  LayerIndices := GetSelectedStrokeIndices;
  Command := nil;
  if FEditHistory <> nil then
    Command := TVectArtCompoundCommand.Create;
  for I := 0 to High(LayerIndices) do
  begin
    LayerIndex := LayerIndices[I];
    Layer := FDocument[LayerIndex];
    ReadStrokeLayer(Layer, Color, Width, OldStyle);
    SetStrokeLayer(FDocument, LayerIndex, Color, Width, NewStyle);
    if (Command <> nil) and (OldStyle <> NewStyle) then
      Command.Add(TVectArtStrokeCommand.Create(FDocument, LayerIndex,
        Color, Width, OldStyle, Color, Width, NewStyle));
  end;
  if (Command <> nil) and (Command.Count > 0) then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
  if FEditorState <> nil then
    FEditorState.LineMifStrokeStyle := NewStyle;
end;

procedure TVectArtObjectPropertiesControl.ApplyStrokeWidth;
var
  Command: TVectArtCompoundCommand;
  I: Integer;
  LayerIndex: Integer;
  LayerIndices: TArray<Integer>;
  NewWidth: Double;
  OldWidth: Single;
  Color: TColor;
  Layer: TVectArtLayer;
  Style: TVectArtMifStrokeStyle;
begin
  if FUpdating or (FDocument = nil) or (FDocument.SelectionCount = 0) or
    SelectedLayersHaveLock then
    Exit;
  if not TryStrToFloat(Trim(FStrokeWidthEdit.Text), NewWidth) then
  begin
    RefreshFromDocument;
    Exit;
  end;
  NewWidth := Max(NewWidth, 0.1);
  LayerIndices := GetSelectedStrokeIndices;
  Command := nil;
  if FEditHistory <> nil then
    Command := TVectArtCompoundCommand.Create;
  for I := 0 to High(LayerIndices) do
  begin
    LayerIndex := LayerIndices[I];
    Layer := FDocument[LayerIndex];
    ReadStrokeLayer(Layer, Color, OldWidth, Style);
    SetStrokeLayer(FDocument, LayerIndex, Color, NewWidth, Style);
    if (Command <> nil) and not SameValue(OldWidth, NewWidth) then
      Command.Add(TVectArtStrokeCommand.Create(FDocument, LayerIndex,
        Color, OldWidth, Style, Color, NewWidth, Style));
  end;
  if (Command <> nil) and (Command.Count > 0) then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
  if FEditorState <> nil then
    FEditorState.LineStrokeWidth := NewWidth;
end;

procedure TVectArtObjectPropertiesControl.ClearEditValue(Edit: TEdit);
begin
  // TCustomEdit.ClearはHandleNeededを呼ぶ。フォーム接続前の初期更新では
  // 親ウィンドウがまだないため、既定で空のEditはそのままにする。
  if (Edit <> nil) and Edit.HandleAllocated then
    Edit.Clear;
end;

procedure TVectArtObjectPropertiesControl.ApplyColor;
var
  Blue: Integer;
  Command: TVectArtCompoundCommand;
  Green: Integer;
  I: Integer;
  LayerIndex: Integer;
  LayerIndices: TArray<Integer>;
  Red: Integer;
  NewColor: TColor;
  OldColor: TColor;
  Value: Integer;
begin
  if FUpdating or (FDocument = nil) or
    (FDocument.SelectionCount = 0) or SelectedLayersHaveLock then
    Exit;
  if not TryStrToInt('$' + StringReplace(Trim(FColorEdit.Text), '#', '', []),
    Value) or (Value < 0) or (Value > $FFFFFF) then
  begin
    RefreshFromDocument;
    Exit;
  end;
  Red := (Value shr 16) and $FF;
  Green := (Value shr 8) and $FF;
  Blue := Value and $FF;
  NewColor := RGB(Red, Green, Blue);
  LayerIndices := GetSelectedFillIndices;
  Command := nil;
  if FEditHistory <> nil then
    Command := TVectArtCompoundCommand.Create;
  for I := 0 to High(LayerIndices) do
  begin
    LayerIndex := LayerIndices[I];
    OldColor := TVectArtRectangleLayer(FDocument[LayerIndex]).FillColor;
    FDocument.SetRectangleFillColor(LayerIndex, NewColor);
    if (Command <> nil) and (OldColor <> NewColor) then
      Command.Add(TVectArtFillColorCommand.Create(FDocument, LayerIndex,
        OldColor, NewColor));
  end;
  if (Command <> nil) and (Command.Count > 0) then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
  if FEditorState <> nil then
    FEditorState.RectangleFillColor := NewColor;
end;

procedure TVectArtObjectPropertiesControl.ApplyGeometry;
var
  AngleRadians: Double;
  ArcLayer: TScreenLayoutArcLayer;
  Bounds: TRectF;
  HeightValue: Double;
  I: Integer;
  LayerIndices: TArray<Integer>;
  NewBounds: TArray<TRectF>;
  NewEndPoint: TPointF;
  NewImagePoints: TVectArtImagePoints;
  NewLeft: Single;
  NewPathVertices: TArray<TScreenLayoutVertex>;
  NewSelectionBounds: TRectF;
  NewStartPoint: TPointF;
  NewTop: Single;
  OldBounds: TArray<TRectF>;
  OldImagePoints: TVectArtImagePoints;
  OldEndPoint: TPointF;
  OldSelectionBounds: TRectF;
  OldStartPoint: TPointF;
  OldPathVertices: TArray<TScreenLayoutVertex>;
  PathLayer: TVectArtPathLayer;
  RectangleLine: TScreenLayoutRectangleLineLayer;
  ImageLayer: TVectArtImageLayer;
  ScaleX: Single;
  ScaleY: Single;
  WidthValue: Double;
  ULength: Single;
  VLength: Single;
  XValue: Double;
  YValue: Double;
begin
  if FUpdating or (FDocument = nil) then
    Exit;
  if (FEditorState <> nil) and
    (FEditorState.OpenGroupChildCount = 1) and
    (FEditorState.OpenGroupChild <> nil) then
  begin
    if FEditorState.OpenGroupChild.Locked or
      not TryGetScreenLayoutLayerBounds(FEditorState.OpenGroupChild,
        OldSelectionBounds) then
      Exit;
    if not TryStrToFloat(Trim(FXEdit.Text), XValue) or
      not TryStrToFloat(Trim(FYEdit.Text), YValue) or
      not TryStrToFloat(Trim(FWidthEdit.Text), WidthValue) or
      not TryStrToFloat(Trim(FHeightEdit.Text), HeightValue) then
    begin
      RefreshFromDocument;
      Exit;
    end;
    WidthValue := Max(WidthValue, MIN_OBJECT_SIZE);
    HeightValue := Max(HeightValue, MIN_OBJECT_SIZE);
    NewSelectionBounds := TRectF.Create(XValue - WidthValue * 0.5,
      YValue - HeightValue * 0.5, XValue + WidthValue * 0.5,
      YValue + HeightValue * 0.5);
    if SameValue(OldSelectionBounds.Left, NewSelectionBounds.Left) and
      SameValue(OldSelectionBounds.Top, NewSelectionBounds.Top) and
      SameValue(OldSelectionBounds.Right, NewSelectionBounds.Right) and
      SameValue(OldSelectionBounds.Bottom, NewSelectionBounds.Bottom) then
      Exit;
    ScaleScreenLayoutLayer(FEditorState.OpenGroupChild,
      OldSelectionBounds, NewSelectionBounds);
    FDocument.Changed;
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TScreenLayoutScaleLayerCommand.Create(
        FDocument, FEditorState.OpenGroupChild, OldSelectionBounds,
        NewSelectionBounds));
    Exit;
  end;
  if (FDocument.SelectionCount = 1) and
    (FDocument.SelectedIndex > 0) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutGroupLayer) then
  begin
    if FDocument[FDocument.SelectedIndex].Locked or
      not TryGetScreenLayoutLayerBounds(
        FDocument[FDocument.SelectedIndex], OldSelectionBounds) then
      Exit;
    if not TryStrToFloat(Trim(FXEdit.Text), XValue) or
      not TryStrToFloat(Trim(FYEdit.Text), YValue) or
      not TryStrToFloat(Trim(FWidthEdit.Text), WidthValue) or
      not TryStrToFloat(Trim(FHeightEdit.Text), HeightValue) then
    begin
      RefreshFromDocument;
      Exit;
    end;
    WidthValue := Max(WidthValue, MIN_OBJECT_SIZE);
    HeightValue := Max(HeightValue, MIN_OBJECT_SIZE);
    NewSelectionBounds := TRectF.Create(XValue - WidthValue * 0.5,
      YValue - HeightValue * 0.5, XValue + WidthValue * 0.5,
      YValue + HeightValue * 0.5);
    if SameValue(OldSelectionBounds.Left, NewSelectionBounds.Left) and
      SameValue(OldSelectionBounds.Top, NewSelectionBounds.Top) and
      SameValue(OldSelectionBounds.Right, NewSelectionBounds.Right) and
      SameValue(OldSelectionBounds.Bottom, NewSelectionBounds.Bottom) then
      Exit;
    ScaleScreenLayoutLayer(FDocument[FDocument.SelectedIndex],
      OldSelectionBounds, NewSelectionBounds);
    FDocument.Changed;
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TScreenLayoutScaleLayerCommand.Create(
        FDocument, FDocument[FDocument.SelectedIndex], OldSelectionBounds,
        NewSelectionBounds));
    Exit;
  end;
  if (FDocument.SelectionCount = 0) or SelectedLayersHaveLock then
    Exit;
  if not TryStrToFloat(Trim(FXEdit.Text), XValue) or
    not TryStrToFloat(Trim(FYEdit.Text), YValue) or
    not TryStrToFloat(Trim(FWidthEdit.Text), WidthValue) or
    not TryStrToFloat(Trim(FHeightEdit.Text), HeightValue) then
  begin
    RefreshFromDocument;
    Exit;
  end;
  if (FDocument.SelectionCount = 1) and
    (FDocument[FDocument.SelectedIndex] is
      TScreenLayoutRectangleLineLayer) then
  begin
    RectangleLine := TScreenLayoutRectangleLineLayer(
      FDocument[FDocument.SelectedIndex]);
    WidthValue := Max(WidthValue, MIN_OBJECT_SIZE);
    HeightValue := Max(HeightValue, MIN_OBJECT_SIZE);
    OldBounds := [RectangleLine.Bounds];
    NewBounds := [TRectF.Create(XValue - WidthValue * 0.5,
      YValue - HeightValue * 0.5, XValue + WidthValue * 0.5,
      YValue + HeightValue * 0.5)];
    if SameValue(OldBounds[0].Left, NewBounds[0].Left) and
      SameValue(OldBounds[0].Top, NewBounds[0].Top) and
      SameValue(OldBounds[0].Right, NewBounds[0].Right) and
      SameValue(OldBounds[0].Bottom, NewBounds[0].Bottom) then
      Exit;
    FDocument.SetRectangleLineBounds(FDocument.SelectedIndex, NewBounds[0]);
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TVectArtBoundsCommand.Create(FDocument,
        [FDocument.SelectedIndex], OldBounds, NewBounds));
    Exit;
  end;
  if (FDocument.SelectionCount = 1) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutArcLayer) then
  begin
    ArcLayer := TScreenLayoutArcLayer(FDocument[FDocument.SelectedIndex]);
    WidthValue := Max(WidthValue, MIN_OBJECT_SIZE);
    HeightValue := Max(HeightValue, MIN_OBJECT_SIZE);
    OldBounds := [ArcLayer.Bounds];
    NewBounds := [TRectF.Create(XValue - WidthValue * 0.5,
      YValue - HeightValue * 0.5, XValue + WidthValue * 0.5,
      YValue + HeightValue * 0.5)];
    if SameValue(OldBounds[0].Left, NewBounds[0].Left) and
      SameValue(OldBounds[0].Top, NewBounds[0].Top) and
      SameValue(OldBounds[0].Right, NewBounds[0].Right) and
      SameValue(OldBounds[0].Bottom, NewBounds[0].Bottom) then
      Exit;
    FDocument.SetArcBounds(FDocument.SelectedIndex, NewBounds[0]);
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TVectArtBoundsCommand.Create(FDocument,
        [FDocument.SelectedIndex], OldBounds, NewBounds));
    Exit;
  end;
  if (FDocument.SelectionCount = 1) and
    (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) and
    not TVectArtPathLayer(FDocument[FDocument.SelectedIndex]).Closed and
    ScreenLayoutPathIsStraightLine(TVectArtPathLayer(
      FDocument[FDocument.SelectedIndex]).Vertices) then
  begin
    PathLayer := TVectArtPathLayer(FDocument[FDocument.SelectedIndex]);
    OldPathVertices := PathLayer.Vertices;
    OldStartPoint := OldPathVertices[0].Position;
    OldEndPoint := OldPathVertices[1].Position;
    WidthValue := Max(WidthValue, MIN_OBJECT_SIZE);
    AngleRadians := DegToRad(HeightValue);
    NewStartPoint := TPointF.Create(
      XValue - Cos(AngleRadians) * WidthValue * 0.5,
      YValue - Sin(AngleRadians) * WidthValue * 0.5);
    NewEndPoint := TPointF.Create(
      XValue + Cos(AngleRadians) * WidthValue * 0.5,
      YValue + Sin(AngleRadians) * WidthValue * 0.5);
    if SameValue(OldStartPoint.X, NewStartPoint.X) and
      SameValue(OldStartPoint.Y, NewStartPoint.Y) and
      SameValue(OldEndPoint.X, NewEndPoint.X) and
      SameValue(OldEndPoint.Y, NewEndPoint.Y) then
      Exit;
    NewPathVertices := CloneScreenLayoutPathVertices(OldPathVertices);
    NewPathVertices[0].Position := NewStartPoint;
    NewPathVertices[1].Position := NewEndPoint;
    FDocument.SetPathVertices(FDocument.SelectedIndex, NewPathVertices);
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TScreenLayoutPathVerticesCommand.Create(
        FDocument, FDocument.SelectedIndex, OldPathVertices,
        NewPathVertices));
    Exit;
  end;
  WidthValue := Max(WidthValue, MIN_OBJECT_SIZE);
  HeightValue := Max(HeightValue, MIN_OBJECT_SIZE);
  if (FDocument.SelectionCount = 1) and
    (FDocument[FDocument.SelectedIndex] is TVectArtImageLayer) then
  begin
    ImageLayer := TVectArtImageLayer(FDocument[FDocument.SelectedIndex]);
    OldImagePoints := ImageLayer.Points;
    ULength := Hypot(OldImagePoints[1].X - OldImagePoints[0].X,
      OldImagePoints[1].Y - OldImagePoints[0].Y);
    VLength := Hypot(OldImagePoints[3].X - OldImagePoints[0].X,
      OldImagePoints[3].Y - OldImagePoints[0].Y);
    if (ULength <= 0) or (VLength <= 0) then
    begin
      RefreshFromDocument;
      Exit;
    end;
    NewImagePoints[0] := TPointF.Create(
      XValue - (OldImagePoints[1].X - OldImagePoints[0].X) / ULength *
        WidthValue * 0.5 -
        (OldImagePoints[3].X - OldImagePoints[0].X) / VLength *
        HeightValue * 0.5,
      YValue - (OldImagePoints[1].Y - OldImagePoints[0].Y) / ULength *
        WidthValue * 0.5 -
        (OldImagePoints[3].Y - OldImagePoints[0].Y) / VLength *
        HeightValue * 0.5);
    NewImagePoints[1] := TPointF.Create(NewImagePoints[0].X +
      (OldImagePoints[1].X - OldImagePoints[0].X) / ULength * WidthValue,
      NewImagePoints[0].Y +
        (OldImagePoints[1].Y - OldImagePoints[0].Y) / ULength * WidthValue);
    NewImagePoints[3] := TPointF.Create(NewImagePoints[0].X +
      (OldImagePoints[3].X - OldImagePoints[0].X) / VLength * HeightValue,
      NewImagePoints[0].Y +
        (OldImagePoints[3].Y - OldImagePoints[0].Y) / VLength * HeightValue);
    NewImagePoints[2] := TPointF.Create(
      NewImagePoints[1].X + NewImagePoints[3].X - NewImagePoints[0].X,
      NewImagePoints[1].Y + NewImagePoints[3].Y - NewImagePoints[0].Y);
    FDocument.SetImagePoints(FDocument.SelectedIndex, NewImagePoints);
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TVectArtImagePointsCommand.Create(FDocument,
        FDocument.SelectedIndex, OldImagePoints, NewImagePoints));
    Exit;
  end;
  if (FDocument.SelectionCount = 1) and
    (FDocument[FDocument.SelectedIndex] is TVectArtPathLayer) then
  begin
    PathLayer := TVectArtPathLayer(FDocument[FDocument.SelectedIndex]);
    OldPathVertices := PathLayer.Vertices;
    OldSelectionBounds := ScreenLayoutPathVerticesBounds(OldPathVertices);
    if SameValue(OldSelectionBounds.Width, 0.0) or
      SameValue(OldSelectionBounds.Height, 0.0) then
    begin
      RefreshFromDocument;
      Exit;
    end;
    NewLeft := XValue - WidthValue * 0.5;
    NewTop := YValue - HeightValue * 0.5;
    NewSelectionBounds := TRectF.Create(NewLeft, NewTop,
      NewLeft + WidthValue, NewTop + HeightValue);
    NewPathVertices := ScaleScreenLayoutPathVertices(OldPathVertices,
      OldSelectionBounds, NewSelectionBounds);
    FDocument.SetPathVertices(FDocument.SelectedIndex, NewPathVertices);
    if FEditHistory <> nil then
      FEditHistory.AddApplied(TScreenLayoutPathVerticesCommand.Create(
        FDocument, FDocument.SelectedIndex, OldPathVertices,
        NewPathVertices));
    Exit;
  end;
  if not SelectedBounds(OldSelectionBounds) then
    Exit;
  NewSelectionBounds := TRectF.Create(XValue - WidthValue * 0.5,
    YValue - HeightValue * 0.5, XValue + WidthValue * 0.5,
    YValue + HeightValue * 0.5);
  ScaleX := NewSelectionBounds.Width / OldSelectionBounds.Width;
  ScaleY := NewSelectionBounds.Height / OldSelectionBounds.Height;
  LayerIndices := GetSelectedRectangleIndices;
  SetLength(OldBounds, Length(LayerIndices));
  SetLength(NewBounds, Length(LayerIndices));
  for I := 0 to High(LayerIndices) do
  begin
    OldBounds[I] := TVectArtRectangleLayer(
      FDocument[LayerIndices[I]]).Bounds;
    Bounds := OldBounds[I];
    NewBounds[I].Left := NewSelectionBounds.Left +
      (Bounds.Left - OldSelectionBounds.Left) * ScaleX;
    NewBounds[I].Right := NewSelectionBounds.Left +
      (Bounds.Right - OldSelectionBounds.Left) * ScaleX;
    NewBounds[I].Top := NewSelectionBounds.Top +
      (Bounds.Top - OldSelectionBounds.Top) * ScaleY;
    NewBounds[I].Bottom := NewSelectionBounds.Top +
      (Bounds.Bottom - OldSelectionBounds.Top) * ScaleY;
    FDocument.SetRectangleBounds(LayerIndices[I], NewBounds[I]);
  end;
  if (FEditHistory <> nil) and
    (not SameValue(OldSelectionBounds.Left, NewSelectionBounds.Left) or
     not SameValue(OldSelectionBounds.Top, NewSelectionBounds.Top) or
     not SameValue(OldSelectionBounds.Right, NewSelectionBounds.Right) or
     not SameValue(OldSelectionBounds.Bottom, NewSelectionBounds.Bottom)) then
    FEditHistory.AddApplied(TVectArtBoundsCommand.Create(FDocument,
      LayerIndices, OldBounds, NewBounds));
end;

function TVectArtObjectPropertiesControl.GetSelectedFillIndices:
  TArray<Integer>;
var
  I: Integer;
  Indices: TList<Integer>;
begin
  Indices := TList<Integer>.Create;
  try
    if FDocument <> nil then
      for I := 1 to FDocument.LayerCount - 1 do
        if FDocument.IsLayerSelected(I) and
          (FDocument[I] is TVectArtRectangleLayer) then
          Indices.Add(I);
    Result := Indices.ToArray;
  finally
    Indices.Free;
  end;
end;

function TVectArtObjectPropertiesControl.GetSelectedOpacityIndices:
  TArray<Integer>;
var
  I: Integer;
  Indices: TList<Integer>;
begin
  Indices := TList<Integer>.Create;
  try
    if FDocument <> nil then
      for I := 1 to FDocument.LayerCount - 1 do
        if FDocument.IsLayerSelected(I) and
          ((FDocument[I] is TVectArtRectangleLayer) or
           (FDocument[I] is TScreenLayoutRectangleLineLayer) or
           (FDocument[I] is TScreenLayoutArcLayer) or
           (FDocument[I] is TVectArtPathLayer) or
           (FDocument[I] is TVectArtImageLayer)) then
          Indices.Add(I);
    Result := Indices.ToArray;
  finally
    Indices.Free;
  end;
end;

procedure TVectArtObjectPropertiesControl.ApplyOpacity;
var
  Command: TVectArtCompoundCommand;
  I: Integer;
  LayerIndex: Integer;
  LayerIndices: TArray<Integer>;
  NewValue: Double;
  OldValue: Single;
begin
  if FUpdating or (FDocument = nil) or
    (FDocument.SelectionCount = 0) then
    Exit;
  if not TryStrToFloat(Trim(FOpacityEdit.Text), NewValue) then
  begin
    RefreshFromDocument;
    Exit;
  end;
  NewValue := EnsureRange(NewValue, 0.0, 100.0) / 100.0;
  LayerIndices := GetSelectedOpacityIndices;
  Command := nil;
  if FEditHistory <> nil then
    Command := TVectArtCompoundCommand.Create;
  for I := 0 to High(LayerIndices) do
  begin
    LayerIndex := LayerIndices[I];
    OldValue := FDocument[LayerIndex].Opacity;
    FDocument.SetLayerOpacity(LayerIndex, NewValue);
    if (Command <> nil) and not SameValue(OldValue, NewValue) then
      Command.Add(TVectArtLayerOpacityCommand.Create(FDocument, LayerIndex,
        OldValue, NewValue));
  end;
  if (Command <> nil) and (Command.Count > 0) then
    FEditHistory.AddApplied(Command)
  else
    Command.Free;
  if FEditorState <> nil then
    FEditorState.RectangleOpacity := NewValue;
end;

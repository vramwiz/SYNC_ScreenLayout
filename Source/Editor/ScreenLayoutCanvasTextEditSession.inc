// 文字編集対象を解決し、入力用バッファとキャンバスの重ね描画を接続する。
procedure TVectArtCanvasControl.BeginNewTextEdit(
  const GuideBounds: TRectF; AutoExpandWidth: Boolean);
var
  Data: TScreenLayoutTextData;
begin
  if (FDocument = nil) or (FDocument.CanvasLayer = nil) then
    Exit;
  FTextBeforeSelection := FDocument.GetSelectedLayerIndices;
  Data := Default(TScreenLayoutTextData);
  Data.Bounds := TRectF.Create(GuideBounds.Left, GuideBounds.Top,
    GuideBounds.Left + 1, GuideBounds.Top + DEFAULT_TEXT_FONT_SIZE);
  Data.FontFamily := DEFAULT_TEXT_FONT_FAMILY;
  Data.FontSize := DEFAULT_TEXT_FONT_SIZE;
  Data.Locked := False;
  Data.Name := NextScreenLayoutLayerName(FDocument, 'Text');
  if FEditorState <> nil then
    Data.Opacity := FEditorState.RectangleOpacity
  else
    Data.Opacity := 1.0;
  Data.RotationDegrees := 0.0;
  Data.Text := DEFAULT_TEXT_VALUE;
  if FEditorState <> nil then
    Data.TextColor := FEditorState.CreationColor
  else
    Data.TextColor := clWhite;
  if FEditorState <> nil then
    Data.PaintStyle := FEditorState.CreationPaintStyle
  else
    Data.PaintStyle := TScreenLayoutPaintStyle.Solid(Data.TextColor);
  Data.Visible := True;
  // クリック配置は幅0を「折り返しなし」として保持し、ドラッグ指定時だけ固定幅を使う。
  if AutoExpandWidth then
    Data.WrapWidth := 0
  else
    Data.WrapWidth := Max(GuideBounds.Width, 1.0);
  FTextLayerIndex := FDocument.InsertText(FDocument.LayerCount, Data);
  FTextLayer := TScreenLayoutTextLayer(FDocument[FTextLayerIndex]);
  FDocument.SetSelectedLayers([FTextLayerIndex]);
  FTextGuideBounds := GuideBounds;
  FTextAutoExpandWidth := AutoExpandWidth;
  FTextNewLayer := True;
  FTextNewPathLayer := False;
  FTextBuffer := DEFAULT_TEXT_VALUE;
  FTextCaretIndex := Length(FTextBuffer);
  FTextSelectionAnchor := 0;
  FTextPreferredCaretX := -1.0;
  FTextCompositionActive := False;
  FTextCompositionCursor := 0;
  FTextCompositionText := '';
  FTextEditor.Text := '';
  FTextEditor.Font.Name := Data.FontFamily;
  FTextEditor.Font.Size := Round(Data.FontSize);
  FTextEditor.Font.Style := Data.FontStyle;
  FTextEditor.Font.Color := Data.TextColor;
  FTextEditing := True;
  UpdateTextLayerFromBuffer;
  UpdateTextEditorBackground;
  FTextEditor.Visible := True;
  FTextEditor.BringToFront;
  FTextEditor.SetFocus;
  RestoreWindowsIme(FTextEditor.Handle, FImeState);
end;

procedure TVectArtCanvasControl.BeginExistingTextEdit(Index: Integer);
var
  Layer: TScreenLayoutTextLayer;
begin
  if (FDocument = nil) or (Index <= 0) or
    (Index >= FDocument.LayerCount) or
    not (FDocument[Index] is TScreenLayoutTextLayer) or
    FDocument[Index].Locked then
    Exit;
  if FTextEditing then
    FinishTextEdit(False);
  Layer := TScreenLayoutTextLayer(FDocument[Index]);
  BeginExistingTextLayerEdit(Layer, Index);
end;

procedure TVectArtCanvasControl.BeginExistingTextLayerEdit(
  Layer: TScreenLayoutTextLayer; Index: Integer);
begin
  if (FDocument = nil) or (Layer = nil) or Layer.Locked then
    Exit;
  if FTextEditing then
    FinishTextEdit(False);
  FTextBeforeSelection := FDocument.GetSelectedLayerIndices;
  if Index > 0 then
    FDocument.SetSelectedLayers([Index])
  else
    FDocument.SetSelectedLayers([]);
  FTextLayerIndex := Index;
  FTextLayer := Layer;
  FTextOriginalData := CaptureScreenLayoutTextData(Layer);
  FTextGuideBounds := TRectF.Create(Layer.Bounds.Left, Layer.Bounds.Top,
    Layer.Bounds.Left + Max(Layer.WrapWidth, Layer.Bounds.Width),
    Layer.Bounds.Top + Max(Layer.Bounds.Height, DEFAULT_TEXT_GUIDE_HEIGHT));
  FTextNewLayer := False;
  FTextAutoExpandWidth := False;
  FTextNewPathLayer := False;
  FTextBuffer := Layer.Text;
  FTextCaretIndex := Length(FTextBuffer);
  FTextSelectionAnchor := FTextCaretIndex;
  FTextPreferredCaretX := -1.0;
  FTextCompositionActive := False;
  FTextCompositionCursor := 0;
  FTextCompositionText := '';
  FTextEditor.Text := '';
  FTextEditor.Font.Name := Layer.FontFamily;
  FTextEditor.Font.Size := Round(Layer.FontSize);
  FTextEditor.Font.Style := Layer.FontStyle;
  FTextEditor.Font.Color := Layer.FillColor;
  FTextEditing := True;
  UpdateTextEditorBounds;
  UpdateTextEditorBackground;
  FTextEditor.Visible := True;
  FTextEditor.BringToFront;
  FTextEditor.SetFocus;
  RestoreWindowsIme(FTextEditor.Handle, FImeState);
end;

function TVectArtCanvasControl.EditingTextLayer: TScreenLayoutTextLayer;
begin
  if FTextEditing then
    Result := FTextLayer
  else
    Result := nil;
end;

procedure TVectArtCanvasControl.BeginNewTextPathEdit(Index: Integer;
  const BeforeSelection: TArray<Integer>);
var
  Layer: TScreenLayoutTextPathLayer;
begin
  if (FDocument = nil) or (Index <= 0) or
    (Index >= FDocument.LayerCount) or
    not (FDocument[Index] is TScreenLayoutTextPathLayer) then
    Exit;
  Layer := TScreenLayoutTextPathLayer(FDocument[Index]);
  FTextBeforeSelection := Copy(BeforeSelection);
  FDocument.SetSelectedLayers([Index]);
  FTextLayerIndex := Index;
  FTextLayer := Layer;
  FTextGuideBounds := TRectF.Create(Layer.Bounds.Left, Layer.Bounds.Top,
    Layer.Bounds.Left + Max(Layer.WrapWidth, Layer.Bounds.Width),
    Layer.Bounds.Top + Max(Layer.Bounds.Height, DEFAULT_TEXT_GUIDE_HEIGHT));
  FTextNewLayer := True;
  FTextNewPathLayer := True;
  FTextAutoExpandWidth := False;
  FTextBuffer := Layer.Text;
  FTextCaretIndex := Length(FTextBuffer);
  FTextSelectionAnchor := 0;
  FTextPreferredCaretX := -1.0;
  FTextCompositionActive := False;
  FTextCompositionCursor := 0;
  FTextCompositionText := '';
  FTextEditor.Text := '';
  FTextEditor.Font.Name := Layer.FontFamily;
  FTextEditor.Font.Size := Round(Layer.FontSize);
  FTextEditor.Font.Style := Layer.FontStyle;
  FTextEditor.Font.Color := Layer.FillColor;
  FTextEditing := True;
  UpdateTextEditorBounds;
  UpdateTextEditorBackground;
  FTextEditor.Visible := True;
  FTextEditor.BringToFront;
  FTextEditor.SetFocus;
  RestoreWindowsIme(FTextEditor.Handle, FImeState);
end;

procedure TVectArtCanvasControl.BeginCreatedTextPathEdit;
var
  BeforeSelection: TArray<Integer>;
  Index: Integer;
begin
  if FShapeCreation.TakeCreatedTextPath(Index, BeforeSelection) then
    BeginNewTextPathEdit(Index, BeforeSelection);
end;

procedure TVectArtCanvasControl.DblClick;
var
  ClientPoint: TPoint;
begin
  if FSkipTextDblClick then
  begin
    FSkipTextDblClick := False;
    Exit;
  end;
  if (FDocument <> nil) and (FDocument.SelectedIndex > 0) and
    (FDocument.SelectedIndex < FDocument.LayerCount) and
    (FDocument[FDocument.SelectedIndex] is TScreenLayoutTextLayer) then
  begin
    GetCursorPos(ClientPoint);
    ClientPoint := ScreenToClient(ClientPoint);
    if not FTextEditing or
      (FTextLayerIndex <> FDocument.SelectedIndex) then
      BeginExistingTextEdit(FDocument.SelectedIndex);
    SetTextCaretFromClientPoint(ClientPoint.X, ClientPoint.Y, False);
    Exit;
  end;
  inherited DblClick;
end;

function TVectArtCanvasControl.TextEditOverlayState:
  TScreenLayoutTextEditOverlayState;
begin
  Result := Default(TScreenLayoutTextEditOverlayState);
  Result.Layer := EditingTextLayer;
  Result.Text := FTextBuffer;
  Result.CaretIndex := FTextCaretIndex;
  Result.SelectionAnchor := FTextSelectionAnchor;
  if FTextCompositionActive then
    Result.CompositionText := FTextCompositionText;
  Result.CompositionPosition := Point(FTextEditor.Left + FTextEditor.Width,
    FTextEditor.Top);
  Result.CompositionFontHeight := FTextEditor.Font.Height;
  Result.CanvasBounds := FCanvasBounds;
  if (FDocument <> nil) and (FDocument.CanvasLayer <> nil) then
  begin
    Result.CanvasWidth := FDocument.CanvasLayer.Width;
    Result.CanvasHeight := FDocument.CanvasLayer.Height;
  end;
  Result.Zoom := FZoom;
  Result.DragActive := FTextDragActive;
  Result.DragStart := FTextDragStart;
  Result.DragCurrent := FTextDragCurrent;
end;

procedure TVectArtCanvasControl.DrawTextEditingOverlay(ACanvas: TCanvas);
begin
  DrawScreenLayoutTextEditOverlay(ACanvas, TextEditOverlayState);
end;

procedure TVectArtCanvasControl.DrawTextEditingOverlayDirect2D(
  ACanvas: TDirect2DCanvas);
begin
  DrawScreenLayoutTextEditOverlay(ACanvas, TextEditOverlayState);
end;

// 文字入力・IME・キャレット操作を扱い、編集確定時に文書とUndo履歴へ反映する。
procedure TVectArtCanvasControl.FinishTextEdit(Cancel,
  RestoreCanvasFocus: Boolean);
var
  AfterSelection: TArray<Integer>;
  CurrentData: TScreenLayoutTextData;
  RemovedData: TScreenLayoutTextData;
  RemovedLayer: TVectArtLayer;
begin
  if not FTextEditing or FTextEnding then
    Exit;
  FTextEnding := True;
  try
    SuspendWindowsIme(FTextEditor.Handle, FImeState);
    FTextEditor.Visible := False;
    if (FDocument <> nil) and (EditingTextLayer <> nil) then
    begin
      CurrentData := CaptureScreenLayoutTextData(EditingTextLayer);
      if FTextNewLayer then
      begin
        if Cancel or (CurrentData.Text = '') then
        begin
          if FTextNewPathLayer then
          begin
            RemovedLayer := FDocument.ExtractLayer(FTextLayerIndex);
            RemovedLayer.Free;
          end
          else
            FDocument.RemoveText(FTextLayerIndex, RemovedData);
          FDocument.SetSelectedLayers(FTextBeforeSelection);
        end
        else if EditHistory <> nil then
        begin
          AfterSelection := FDocument.GetSelectedLayerIndices;
          if FTextNewPathLayer then
            EditHistory.AddApplied(TScreenLayoutInsertTextPathCommand.Create(
              FDocument, FTextLayerIndex,
              TScreenLayoutTextPathLayer(FDocument[FTextLayerIndex]),
              FTextBeforeSelection, AfterSelection))
          else
            EditHistory.AddApplied(TScreenLayoutInsertTextCommand.Create(
              FDocument, FTextLayerIndex, CurrentData,
              FTextBeforeSelection, AfterSelection));
        end;
      end
      else if (FTextLayerIndex > 0) and Cancel then
        FDocument.SetTextData(FTextLayerIndex, FTextOriginalData)
      else if (FTextLayerIndex > 0) and (CurrentData.Text = '') then
      begin
        FDocument.RemoveText(FTextLayerIndex, RemovedData);
        AfterSelection := FDocument.GetSelectedLayerIndices;
        if EditHistory <> nil then
          EditHistory.AddApplied(TScreenLayoutDeleteTextCommand.Create(
            FDocument, FTextLayerIndex, FTextOriginalData,
            FTextBeforeSelection, AfterSelection));
      end
      else if FTextLayerIndex > 0 then
      begin
        if EditHistory <> nil then
          EditHistory.AddApplied(TScreenLayoutTextDataCommand.Create(FDocument,
            FTextLayerIndex, FTextOriginalData, CurrentData));
      end
      else if Cancel then
        FDocument.SetTextLayerData(EditingTextLayer, FTextOriginalData)
      else if EditHistory <> nil then
        EditHistory.AddApplied(TScreenLayoutTextDataCommand.CreateForLayer(
          FDocument, EditingTextLayer, FTextOriginalData, CurrentData));
    end;
    FTextEditing := False;
    FTextLayerIndex := -1;
    FTextLayer := nil;
    FTextNewLayer := False;
    FTextNewPathLayer := False;
    FTextAutoExpandWidth := False;
    FTextBuffer := '';
    FTextCaretIndex := 0;
    FTextSelectionAnchor := 0;
    FTextPreferredCaretX := -1.0;
    FTextCompositionActive := False;
    FTextCompositionCursor := 0;
    FTextCompositionText := '';
    FTextEditor.Text := '';
    if RestoreCanvasFocus and
      not (csDestroying in ComponentState) and
      (Parent <> nil) and not (csDestroying in Parent.ComponentState) and
      not Application.Terminated and CanFocus then
      SetFocus;
    Invalidate;
  finally
    FTextEnding := False;
  end;
end;

procedure TVectArtCanvasControl.FinishTextEditAndSelect(
  RestoreCanvasFocus: Boolean);
begin
  if not FTextEditing then
    Exit;
  FinishTextEdit(False, RestoreCanvasFocus);
  if (FEditorState <> nil) and
    (FEditorState.CurrentTool in [vetText, vetTextPath]) then
    FEditorState.CurrentTool := vetSelect;
end;

procedure TVectArtCanvasControl.TextEditorCommittedText(Sender: TObject;
  const Text: string);
var
  InputText: string;
begin
  if not FTextEditing or FTextEnding or (Text = '') then
    Exit;
  FTextCompositionActive := False;
  FTextCompositionCursor := 0;
  FTextCompositionText := '';
  InputText := Text;
  if EditingTextLayer is TScreenLayoutTextPathLayer then
    InputText := NormalizeScreenLayoutTextPathText(InputText);
  InsertScreenLayoutTextAtCaret(FTextBuffer, FTextCaretIndex,
    FTextSelectionAnchor, FTextPreferredCaretX, InputText);
  UpdateTextLayerFromBuffer;
end;

procedure TVectArtCanvasControl.TextEditorComposition(Sender: TObject;
  const Text: string; CursorPosition: Integer; Active: Boolean);
begin
  if not FTextEditing or FTextEnding then
    Exit;
  FTextCompositionActive := Active;
  FTextCompositionCursor := EnsureRange(CursorPosition, 0, Length(Text));
  FTextCompositionText := Text;
  UpdateTextEditorBounds;
  FTextEditor.BringToFront;
  Invalidate;
end;

procedure TVectArtCanvasControl.TextEditorExit(Sender: TObject);
begin
  if FTextEditing and not FTextEnding then
    FinishTextEditAndSelect(False);
end;

procedure TVectArtCanvasControl.MoveTextCaretVertical(Direction: Integer;
  ExtendSelection: Boolean);
var
  CaretLines: TArray<TScreenLayoutCaretLine>;
  CurrentLine: Integer;
  Font: ISkFont;
  I: Integer;
  Layer: TScreenLayoutTextLayer;
  TargetLine: Integer;
begin
  Layer := EditingTextLayer;
  if Layer = nil then
    Exit;
  CaretLines := BuildScreenLayoutTextCaretLines(FTextBuffer,
    Layer.FontFamily, Layer.FontSize, Layer.WrapWidth, Layer.FontStyle,
    Layer.LetterSpacingRatio, Layer.LineSpacingRatio);
  if Length(CaretLines) = 0 then
    Exit;
  CurrentLine := 0;
  for I := 0 to High(CaretLines) do
    if (FTextCaretIndex >= CaretLines[I].StartIndex) and
      (FTextCaretIndex <= CaretLines[I].EndIndex) then
      CurrentLine := I;
  if FTextPreferredCaretX < 0 then
  begin
    Font := CreateScreenLayoutTextFont(Layer.FontFamily, Layer.FontSize,
      Layer.FontStyle);
    FTextPreferredCaretX := MeasureScreenLayoutText(Copy(FTextBuffer,
      CaretLines[CurrentLine].StartIndex + 1,
      FTextCaretIndex - CaretLines[CurrentLine].StartIndex), Font,
      Layer.FontSize * Layer.LetterSpacingRatio);
  end;
  TargetLine := EnsureRange(CurrentLine + Direction, 0,
    High(CaretLines));
  FTextCaretIndex := ScreenLayoutTextCaretIndexAtLineX(
    CaretLines[TargetLine], Layer.FontFamily, Layer.FontSize,
    FTextPreferredCaretX, Layer.FontStyle, Layer.LetterSpacingRatio);
  if not ExtendSelection then
    FTextSelectionAnchor := FTextCaretIndex;
  UpdateTextEditorBounds;
  Invalidate;
end;

procedure TVectArtCanvasControl.SetTextCaretFromClientPoint(X, Y: Integer;
  ExtendSelection: Boolean);
var
  InverseTransform: TScreenLayoutTransform;
  Center: TPointF;
  Font: ISkFont;
  Layout: TScreenLayoutTextLayout;
  Layer: TScreenLayoutTextLayer;
  LineIndex: Integer;
  LineWidth: Single;
  LocalPoint: TPointF;
  LogicalPoint: TPointF;
  ScaleX: Single;
  ScaleY: Single;
  TargetX: Single;
  TargetY: Single;
begin
  Layer := EditingTextLayer;
  if (Layer = nil) or (FDocument = nil) then
    Exit;
  LogicalPoint := TPointF.Create(
    ScreenToLogicalX(X, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Width),
    ScreenToLogicalY(Y, FCanvasBounds, FZoom,
      FDocument.CanvasLayer.Height));
  Center := TPointF.Create((Layer.Bounds.Left + Layer.Bounds.Right) * 0.5,
    (Layer.Bounds.Top + Layer.Bounds.Bottom) * 0.5);
  if Layer.Transform.Inverse(InverseTransform) then
    LogicalPoint := InverseTransform.Map(LogicalPoint);
  LocalPoint := RotatePointAround(LogicalPoint, Center,
    -Layer.RotationDegrees);
  if Layer.FlipHorizontal then
    LocalPoint.X := 2 * Center.X - LocalPoint.X;
  if Layer.FlipVertical then
    LocalPoint.Y := 2 * Center.Y - LocalPoint.Y;
  Layout := BuildScreenLayoutTextLayout(FTextBuffer, Layer.FontFamily,
    Layer.FontSize, Layer.WrapWidth, Layer.FontStyle,
    Layer.LetterSpacingRatio, Layer.LineSpacingRatio);
  if Layer is TScreenLayoutTextPathLayer then
  begin
    ScaleX := 1.0;
    ScaleY := 1.0;
  end
  else
  begin
    ScaleX := Layer.Bounds.Width / Max(Layout.Width, 1.0);
    ScaleY := Layer.Bounds.Height / Max(Layout.Height, Layer.FontSize);
  end;
  TargetX := (LocalPoint.X - Layer.Bounds.Left) /
    Max(ScaleX, 0.0001);
  TargetY := (LocalPoint.Y - Layer.Bounds.Top) /
    Max(ScaleY, 0.0001);
  LineIndex := EnsureRange(Floor(TargetY /
    Max(Layout.LineHeight, 1.0)), 0, High(Layout.Lines));
  Font := CreateScreenLayoutTextFont(Layer.FontFamily, Layer.FontSize,
    Layer.FontStyle);
  LineWidth := MeasureScreenLayoutText(Layout.Lines[LineIndex], Font,
    Layer.FontSize * Layer.LetterSpacingRatio);
  TargetX := TargetX - HorizontalTextAlignmentOffset(Layer.Alignment,
    Layout.Width, LineWidth);
  FTextCaretIndex := ScreenLayoutTextCaretIndexAtPoint(FTextBuffer,
    Layer.FontFamily, Layer.FontSize, Layer.WrapWidth,
    TargetX, TargetY,
    Layer.FontStyle, Layer.LetterSpacingRatio, Layer.LineSpacingRatio);
  if not ExtendSelection then
    FTextSelectionAnchor := FTextCaretIndex;
  FTextPreferredCaretX := -1.0;
  UpdateTextEditorBounds;
  UpdateTextEditorBackground;
  FTextEditor.Visible := True;
  FTextEditor.BringToFront;
  FTextEditor.SetFocus;
  Invalidate;
end;

procedure TVectArtCanvasControl.TextEditorKeyDown(Sender: TObject;
  var Key: Word; Shift: TShiftState);
var
  CaretLines: TArray<TScreenLayoutCaretLine>;
  CurrentLine: Integer;
  DeleteCount: Integer;
  ExtendSelection: Boolean;
  I: Integer;
  InputText: string;
  Layer: TScreenLayoutTextLayer;
  SelectionEnd: Integer;
  SelectionStart: Integer;
begin
  Layer := EditingTextLayer;
  if (FDocument = nil) or (Layer = nil) then
    Exit;
  // 変換確定のEnterなどはIME自身へ渡す。ここで編集キーとして扱うと、
  // 漢字変換の確定と同時にDocumentへ改行が挿入される。
  if FTextCompositionActive then
    Exit;
  ExtendSelection := ssShift in Shift;
  if ssCtrl in Shift then
  begin
    case Key of
      Ord('A'):
        begin
          Key := 0;
          FTextSelectionAnchor := 0;
          FTextCaretIndex := Length(FTextBuffer);
          FTextPreferredCaretX := -1.0;
          UpdateTextEditorBounds;
          Invalidate;
        end;
      Ord('C'):
        begin
          Key := 0;
          SelectionStart := Min(FTextCaretIndex, FTextSelectionAnchor);
          SelectionEnd := Max(FTextCaretIndex, FTextSelectionAnchor);
          if SelectionStart <> SelectionEnd then
            Clipboard.AsText := Copy(FTextBuffer, SelectionStart + 1,
              SelectionEnd - SelectionStart);
        end;
      Ord('X'):
        begin
          Key := 0;
          SelectionStart := Min(FTextCaretIndex, FTextSelectionAnchor);
          SelectionEnd := Max(FTextCaretIndex, FTextSelectionAnchor);
          if SelectionStart <> SelectionEnd then
          begin
            Clipboard.AsText := Copy(FTextBuffer, SelectionStart + 1,
              SelectionEnd - SelectionStart);
            DeleteScreenLayoutTextSelection(FTextBuffer, FTextCaretIndex,
              FTextSelectionAnchor, FTextPreferredCaretX);
            UpdateTextLayerFromBuffer;
          end;
        end;
      Ord('V'):
        begin
          Key := 0;
          InputText := Clipboard.AsText;
          if Layer is TScreenLayoutTextPathLayer then
            InputText := NormalizeScreenLayoutTextPathText(InputText);
          InsertScreenLayoutTextAtCaret(FTextBuffer, FTextCaretIndex,
            FTextSelectionAnchor, FTextPreferredCaretX, InputText);
          UpdateTextLayerFromBuffer;
        end;
      VK_HOME:
        begin
          Key := 0;
          FTextCaretIndex := 0;
          if not ExtendSelection then
            FTextSelectionAnchor := FTextCaretIndex;
          FTextPreferredCaretX := -1.0;
          UpdateTextEditorBounds;
          Invalidate;
        end;
      VK_END:
        begin
          Key := 0;
          FTextCaretIndex := Length(FTextBuffer);
          if not ExtendSelection then
            FTextSelectionAnchor := FTextCaretIndex;
          FTextPreferredCaretX := -1.0;
          UpdateTextEditorBounds;
          Invalidate;
        end;
    end;
    if Key = 0 then
      Exit;
  end;
  case Key of
    VK_ESCAPE:
      begin
        Key := 0;
        FinishTextEdit(True);
      end;
    VK_RETURN:
      begin
        Key := 0;
        if Layer is TScreenLayoutTextPathLayer then
        begin
          FinishTextEditAndSelect(True);
          Exit;
        end;
        InsertScreenLayoutTextAtCaret(FTextBuffer, FTextCaretIndex,
          FTextSelectionAnchor, FTextPreferredCaretX, sLineBreak);
        UpdateTextLayerFromBuffer;
      end;
    VK_BACK:
      begin
        Key := 0;
        if DeleteScreenLayoutTextSelection(FTextBuffer, FTextCaretIndex,
          FTextSelectionAnchor, FTextPreferredCaretX) then
        begin
          UpdateTextLayerFromBuffer;
          Exit;
        end;
        if FTextCaretIndex <= 0 then
          Exit;
        DeleteCount := 1;
        if (FTextCaretIndex >= 2) and
          (FTextBuffer[FTextCaretIndex - 1] = #13) and
          (FTextBuffer[FTextCaretIndex] = #10) then
          DeleteCount := 2
        else if (FTextCaretIndex >= 2) and
          (Ord(FTextBuffer[FTextCaretIndex - 1]) >= $D800) and
          (Ord(FTextBuffer[FTextCaretIndex - 1]) <= $DBFF) and
          (Ord(FTextBuffer[FTextCaretIndex]) >= $DC00) and
          (Ord(FTextBuffer[FTextCaretIndex]) <= $DFFF) then
          DeleteCount := 2;
        Delete(FTextBuffer, FTextCaretIndex - DeleteCount + 1,
          DeleteCount);
        Dec(FTextCaretIndex, DeleteCount);
        FTextSelectionAnchor := FTextCaretIndex;
        FTextPreferredCaretX := -1.0;
        UpdateTextLayerFromBuffer;
      end;
    VK_DELETE:
      begin
        Key := 0;
        if DeleteScreenLayoutTextSelection(FTextBuffer, FTextCaretIndex,
          FTextSelectionAnchor, FTextPreferredCaretX) then
        begin
          UpdateTextLayerFromBuffer;
          Exit;
        end;
        if FTextCaretIndex >= Length(FTextBuffer) then
          Exit;
        DeleteCount := 1;
        if (FTextCaretIndex + 2 <= Length(FTextBuffer)) and
          (FTextBuffer[FTextCaretIndex + 1] = #13) and
          (FTextBuffer[FTextCaretIndex + 2] = #10) then
          DeleteCount := 2
        else if (FTextCaretIndex + 2 <= Length(FTextBuffer)) and
          (Ord(FTextBuffer[FTextCaretIndex + 1]) >= $D800) and
          (Ord(FTextBuffer[FTextCaretIndex + 1]) <= $DBFF) and
          (Ord(FTextBuffer[FTextCaretIndex + 2]) >= $DC00) and
          (Ord(FTextBuffer[FTextCaretIndex + 2]) <= $DFFF) then
          DeleteCount := 2;
        Delete(FTextBuffer, FTextCaretIndex + 1, DeleteCount);
        FTextSelectionAnchor := FTextCaretIndex;
        FTextPreferredCaretX := -1.0;
        UpdateTextLayerFromBuffer;
      end;
    VK_LEFT:
      begin
        Key := 0;
        MoveScreenLayoutTextCaretHorizontal(FTextBuffer, FTextCaretIndex,
          FTextSelectionAnchor, FTextPreferredCaretX, -1,
          ExtendSelection);
        UpdateTextEditorBounds;
        Invalidate;
      end;
    VK_RIGHT:
      begin
        Key := 0;
        MoveScreenLayoutTextCaretHorizontal(FTextBuffer, FTextCaretIndex,
          FTextSelectionAnchor, FTextPreferredCaretX, 1,
          ExtendSelection);
        UpdateTextEditorBounds;
        Invalidate;
      end;
    VK_UP:
      begin
        Key := 0;
        MoveTextCaretVertical(-1, ExtendSelection);
      end;
    VK_DOWN:
      begin
        Key := 0;
        MoveTextCaretVertical(1, ExtendSelection);
      end;
    VK_HOME:
      begin
        Key := 0;
        CaretLines := BuildScreenLayoutTextCaretLines(FTextBuffer,
          Layer.FontFamily, Layer.FontSize, Layer.WrapWidth,
          Layer.FontStyle, Layer.LetterSpacingRatio,
          Layer.LineSpacingRatio);
        CurrentLine := 0;
        for I := 0 to High(CaretLines) do
          if (FTextCaretIndex >= CaretLines[I].StartIndex) and
            (FTextCaretIndex <= CaretLines[I].EndIndex) then
            CurrentLine := I;
        if Length(CaretLines) > 0 then
          FTextCaretIndex := CaretLines[CurrentLine].StartIndex;
        if not ExtendSelection then
          FTextSelectionAnchor := FTextCaretIndex;
        FTextPreferredCaretX := -1.0;
        UpdateTextEditorBounds;
        Invalidate;
      end;
    VK_END:
      begin
        Key := 0;
        CaretLines := BuildScreenLayoutTextCaretLines(FTextBuffer,
          Layer.FontFamily, Layer.FontSize, Layer.WrapWidth,
          Layer.FontStyle, Layer.LetterSpacingRatio,
          Layer.LineSpacingRatio);
        CurrentLine := 0;
        for I := 0 to High(CaretLines) do
          if (FTextCaretIndex >= CaretLines[I].StartIndex) and
            (FTextCaretIndex <= CaretLines[I].EndIndex) then
            CurrentLine := I;
        if Length(CaretLines) > 0 then
          FTextCaretIndex := CaretLines[CurrentLine].EndIndex;
        if not ExtendSelection then
          FTextSelectionAnchor := FTextCaretIndex;
        FTextPreferredCaretX := -1.0;
        UpdateTextEditorBounds;
        Invalidate;
      end;
  end;
end;

procedure TVectArtCanvasControl.UpdateTextEditorBackground;
var
  BlueTotal: Integer;
  ColorValue: COLORREF;
  EditorRect: TRect;
  GreenTotal: Integer;
  I: Integer;
  J: Integer;
  RedTotal: Integer;
  SampleCount: Integer;
  SampleX: Integer;
  SampleY: Integer;
begin
  EditorRect := Rect(ToScreenX(FTextGuideBounds.Left),
    ToScreenY(FTextGuideBounds.Top), ToScreenX(FTextGuideBounds.Right),
    ToScreenY(FTextGuideBounds.Bottom));
  RedTotal := 0;
  GreenTotal := 0;
  BlueTotal := 0;
  SampleCount := 0;
  for J := 0 to 2 do
    for I := 0 to 2 do
    begin
      SampleX := EditorRect.Left +
        (EditorRect.Width * (I + 1)) div 4;
      SampleY := EditorRect.Top +
        (EditorRect.Height * (J + 1)) div 4;
      if not PtInRect(ClientRect, Point(SampleX, SampleY)) then
        Continue;
      ColorValue := GetPixel(Canvas.Handle, SampleX, SampleY);
      if ColorValue = CLR_INVALID then
        Continue;
      Inc(RedTotal, GetRValue(ColorValue));
      Inc(GreenTotal, GetGValue(ColorValue));
      Inc(BlueTotal, GetBValue(ColorValue));
      Inc(SampleCount);
    end;
  if SampleCount > 0 then
  begin
    FTextEditor.Color := RGB(RedTotal div SampleCount,
      GreenTotal div SampleCount, BlueTotal div SampleCount);
    FTextInputOutlineColor := clWhite;
  end
  else
  begin
    FTextEditor.Color := TColor($00303030);
    FTextInputOutlineColor := clWhite;
  end;
end;

procedure TVectArtCanvasControl.UpdateTextEditorBounds;
var
  CaretLayout: TScreenLayoutTextLayout;
  CaretPoint: TPointF;
  Center: TPointF;
  FullLayout: TScreenLayoutTextLayout;
  IndividualLetterSpacingRatios: TArray<Single>;
  LastLine: Integer;
  Layer: TScreenLayoutTextLayer;
  LineWidth: Single;
  Prefix: string;
  ScaleX: Single;
  ScaleY: Single;
  ScreenPoint: TPoint;
begin
  Layer := EditingTextLayer;
  if (Layer = nil) or (FDocument = nil) then
    Exit;
  IndividualLetterSpacingRatios := Layer.IndividualLetterSpacingRatios;
  FullLayout := BuildScreenLayoutTextLayout(FTextBuffer, Layer.FontFamily,
    Layer.FontSize, Layer.WrapWidth, Layer.FontStyle,
    Layer.LetterSpacingRatio, Layer.LineSpacingRatio,
    IndividualLetterSpacingRatios);
  if Layer is TScreenLayoutTextPathLayer then
  begin
    ScaleX := 1.0;
    ScaleY := 1.0;
  end
  else
  begin
    ScaleX := Layer.Bounds.Width / Max(FullLayout.Width, 1.0);
    ScaleY := Layer.Bounds.Height / Max(FullLayout.Height, Layer.FontSize);
  end;
  FTextEditor.Font.Name := Layer.FontFamily;
  FTextEditor.Font.Height := -Max(Round(Layer.FontSize * ScaleY * FZoom), 1);
  FTextEditor.Font.Style := Layer.FontStyle;
  FTextEditor.Font.Color := Layer.FillColor;
  Prefix := Copy(FTextBuffer, 1, FTextCaretIndex);
  CaretLayout := BuildScreenLayoutTextLayout(Prefix, Layer.FontFamily,
    Layer.FontSize, Layer.WrapWidth, Layer.FontStyle,
    Layer.LetterSpacingRatio, Layer.LineSpacingRatio,
    IndividualLetterSpacingRatios);
  LastLine := Max(High(CaretLayout.Lines), 0);
  CaretPoint := TPointF.Create(Layer.Bounds.Left,
    Layer.Bounds.Top + LastLine * CaretLayout.LineHeight * ScaleY);
  if Length(CaretLayout.Lines) > 0 then
  begin
    LineWidth := MeasureScreenLayoutText(FullLayout.Lines[
      Min(LastLine, High(FullLayout.Lines))], CreateScreenLayoutTextFont(
      Layer.FontFamily, Layer.FontSize, Layer.FontStyle),
      Layer.FontSize * Layer.LetterSpacingRatio, Layer.FontSize,
      IndividualLetterSpacingRatios,
      FullLayout.LineGapOffsets[Min(LastLine, High(FullLayout.Lines))]);
    CaretPoint.X := CaretPoint.X +
      HorizontalTextAlignmentOffset(Layer.Alignment, FullLayout.Width,
        LineWidth) * ScaleX + MeasureScreenLayoutText(
          CaretLayout.Lines[LastLine], CreateScreenLayoutTextFont(
            Layer.FontFamily, Layer.FontSize, Layer.FontStyle),
          Layer.FontSize * Layer.LetterSpacingRatio, Layer.FontSize,
          IndividualLetterSpacingRatios,
          CaretLayout.LineGapOffsets[LastLine]) * ScaleX;
  end;
  Center := TPointF.Create((Layer.Bounds.Left + Layer.Bounds.Right) * 0.5,
    (Layer.Bounds.Top + Layer.Bounds.Bottom) * 0.5);
  if Layer.FlipHorizontal then
    CaretPoint.X := 2 * Center.X - CaretPoint.X;
  if Layer.FlipVertical then
    CaretPoint.Y := 2 * Center.Y - CaretPoint.Y;
  CaretPoint := RotatePointAround(CaretPoint, Center,
    Layer.RotationDegrees);
  CaretPoint := Layer.Transform.Map(CaretPoint);
  ScreenPoint := Point(ToScreenX(CaretPoint.X), ToScreenY(CaretPoint.Y));
  ScreenPoint.X := EnsureRange(ScreenPoint.X, FCanvasBounds.Left,
    Max(FCanvasBounds.Right - TEXT_INPUT_EDIT_WIDTH, FCanvasBounds.Left));
  ScreenPoint.Y := EnsureRange(ScreenPoint.Y, FCanvasBounds.Top,
    Max(FCanvasBounds.Bottom - 1, FCanvasBounds.Top));
  FTextEditor.SetBounds(ScreenPoint.X, ScreenPoint.Y,
    TEXT_INPUT_EDIT_WIDTH,
    Max(Round(CaretLayout.LineHeight * ScaleY * FZoom), 1));
end;

procedure TVectArtCanvasControl.UpdateTextLayerFromBuffer;
var
  Data: TScreenLayoutTextData;
  Layout: TScreenLayoutTextLayout;
begin
  if (EditingTextLayer = nil) or (FDocument = nil) then
    Exit;
  Data := CaptureScreenLayoutTextData(EditingTextLayer);
  if Data.Text <> FTextBuffer then
    SetLength(Data.IndividualLetterSpacingRatios, 0);
  Data.Text := FTextBuffer;
  if FTextNewLayer and not FTextNewPathLayer then
  begin
    // WrapWidth=0も自動幅の永続的な印として扱い、通知中のUI再同期で入力状態が変わっても固定幅へ戻さない。
    if FTextAutoExpandWidth or (Data.WrapWidth <= 0) then
    begin
      Layout := BuildScreenLayoutTextLayout(Data.Text, Data.FontFamily,
        Data.FontSize, 0, Data.FontStyle, Data.LetterSpacingRatio,
        Data.LineSpacingRatio);
      Data.WrapWidth := 0;
      FTextGuideBounds.Right := FTextGuideBounds.Left + Max(Layout.Width, 1.0);
    end
    else
      Data.WrapWidth := Max(FTextGuideBounds.Width, 1.0);
    Layout := BuildScreenLayoutTextLayout(Data.Text, Data.FontFamily,
      Data.FontSize, Data.WrapWidth, Data.FontStyle, Data.LetterSpacingRatio,
      Data.LineSpacingRatio);
    Data.Bounds := TRectF.Create(FTextGuideBounds.Left, FTextGuideBounds.Top,
      FTextGuideBounds.Left + Max(Layout.Width, 1.0),
      FTextGuideBounds.Top + Max(Layout.Height, Data.FontSize));
  end;
  FDocument.SetTextLayerData(EditingTextLayer, Data);
  UpdateTextEditorBounds;
  Invalidate;
end;

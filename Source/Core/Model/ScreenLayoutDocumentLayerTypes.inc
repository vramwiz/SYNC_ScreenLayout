// 文書が所有する各レイヤーの初期値と、可変長データのコピー・検証を管理する。
procedure TScreenLayoutGroupLayer.AddChild(Layer: TVectArtLayer);
begin
  if Layer = nil then
    raise EArgumentNilException.Create('Layer');
  FChildren.Add(Layer);
end;

constructor TScreenLayoutGroupLayer.Create(const AName: string);
begin
  inherited Create(vlkGroup, AName);
  FChildren := TObjectList<TVectArtLayer>.Create(True);
end;

destructor TScreenLayoutGroupLayer.Destroy;
begin
  FChildren.Free;
  inherited Destroy;
end;

function TScreenLayoutGroupLayer.ExtractChild(Index: Integer): TVectArtLayer;
begin
  Result := FChildren.Extract(FChildren[Index]);
end;

function TScreenLayoutGroupLayer.GetChild(Index: Integer): TVectArtLayer;
begin
  Result := FChildren[Index];
end;

function TScreenLayoutGroupLayer.GetChildCount: Integer;
begin
  Result := FChildren.Count;
end;

procedure TScreenLayoutGroupLayer.InsertChild(Index: Integer;
  Layer: TVectArtLayer);
begin
  if Layer = nil then
    raise EArgumentNilException.Create('Layer');
  FChildren.Insert(EnsureRange(Index, 0, FChildren.Count), Layer);
end;

function UniformScreenLayoutStrokeWidthPoints:
  TArray<TScreenLayoutStrokeWidthPoint>;
begin
  SetLength(Result, 2);
  Result[0].Offset := 0;
  Result[0].LeftScale := 1;
  Result[0].RightScale := 1;
  Result[1].Offset := 1;
  Result[1].LeftScale := 1;
  Result[1].RightScale := 1;
end;

function UniformScreenLayoutCornerRadii(
  Radius: Single): TScreenLayoutCornerRadii;
begin
  Radius := Max(Radius, 0.0);
  Result.TopLeft := Radius;
  Result.TopRight := Radius;
  Result.BottomRight := Radius;
  Result.BottomLeft := Radius;
end;

function ClampScreenLayoutCornerRadii(const Bounds: TRectF;
  const Value: TScreenLayoutCornerRadii): TScreenLayoutCornerRadii;
var
  Height: Single;
  Scale: Single;
  Sum: Single;
  Width: Single;
begin
  Result.TopLeft := Max(Value.TopLeft, 0.0);
  Result.TopRight := Max(Value.TopRight, 0.0);
  Result.BottomRight := Max(Value.BottomRight, 0.0);
  Result.BottomLeft := Max(Value.BottomLeft, 0.0);
  Width := Max(Bounds.Width, 0.0);
  Height := Max(Bounds.Height, 0.0);
  Scale := 1.0;
  Sum := Result.TopLeft + Result.TopRight;
  if Sum > 0 then
    Scale := Min(Scale, Width / Sum);
  Sum := Result.BottomLeft + Result.BottomRight;
  if Sum > 0 then
    Scale := Min(Scale, Width / Sum);
  Sum := Result.TopLeft + Result.BottomLeft;
  if Sum > 0 then
    Scale := Min(Scale, Height / Sum);
  Sum := Result.TopRight + Result.BottomRight;
  if Sum > 0 then
    Scale := Min(Scale, Height / Sum);
  if Scale < 1.0 then
  begin
    Result.TopLeft := Result.TopLeft * Scale;
    Result.TopRight := Result.TopRight * Scale;
    Result.BottomRight := Result.BottomRight * Scale;
    Result.BottomLeft := Result.BottomLeft * Scale;
  end;
end;

function CopyShapeContours(
  const Source: TArray<TScreenLayoutContour>): TArray<TScreenLayoutContour>;
var
  I: Integer;
begin
  SetLength(Result, Length(Source));
  for I := 0 to High(Source) do
    Result[I].Vertices := Copy(Source[I].Vertices);
end;

procedure ValidateShapeContours(
  const Contours: TArray<TScreenLayoutContour>);
var
  I: Integer;
begin
  if Length(Contours) = 0 then
    raise EArgumentException.Create('Shape must contain at least one contour');
  for I := 0 to High(Contours) do
    if Length(Contours[I].Vertices) < 3 then
      raise EArgumentException.CreateFmt(
        'Shape contour %d must contain at least three vertices', [I]);
end;

function ShapeContoursEqual(const Left,
  Right: TArray<TScreenLayoutContour>): Boolean;
var
  ContourIndex: Integer;
  VertexIndex: Integer;
begin
  if Length(Left) <> Length(Right) then
    Exit(False);
  for ContourIndex := 0 to High(Left) do
  begin
    if Length(Left[ContourIndex].Vertices) <>
      Length(Right[ContourIndex].Vertices) then
      Exit(False);
    for VertexIndex := 0 to High(Left[ContourIndex].Vertices) do
      with Left[ContourIndex].Vertices[VertexIndex] do
      begin
        if not SameValue(Position.X,
          Right[ContourIndex].Vertices[VertexIndex].Position.X) or
          not SameValue(Position.Y,
          Right[ContourIndex].Vertices[VertexIndex].Position.Y) or
          not SameValue(IncomingControl.X,
          Right[ContourIndex].Vertices[VertexIndex].IncomingControl.X) or
          not SameValue(IncomingControl.Y,
          Right[ContourIndex].Vertices[VertexIndex].IncomingControl.Y) or
          not SameValue(OutgoingControl.X,
          Right[ContourIndex].Vertices[VertexIndex].OutgoingControl.X) or
          not SameValue(OutgoingControl.Y,
          Right[ContourIndex].Vertices[VertexIndex].OutgoingControl.Y) or
          (OutgoingSegment <>
          Right[ContourIndex].Vertices[VertexIndex].OutgoingSegment) or
          (Kind <> Right[ContourIndex].Vertices[VertexIndex].Kind) then
          Exit(False);
      end;
  end;
  Result := True;
end;

{ TScreenLayoutContour }

function TScreenLayoutContour.SegmentCount: Integer;
begin
  Result := Length(Vertices);
end;

function VectArtStrokeDashIntervals(Style: TVectArtMifStrokeStyle;
  Width: Single): TArray<Single>;
begin
  Width := Max(Width, 0.1);
  case Style of
    vssDotted:
      Result := [Width, Width * 2];
    vssShortDash:
      Result := [Width * 3, Width * 3];
    vssDashDot:
      Result := [Width * 6, Width * 2, Width, Width * 2];
    vssDashDotDot:
      Result := [Width * 6, Width * 2, Width, Width * 2,
        Width, Width * 2];
    vssSparseDotted:
      Result := [Width, Width * 4];
    vssMediumDash:
      Result := [Width * 5, Width * 2];
    vssLongDashDot:
      Result := [Width * 9, Width * 2, Width, Width * 2];
    vssLongDash:
      Result := [Width * 9, Width * 3];
  else
    Result := nil;
  end;
end;

function VectArtStrokeUsesRoundCaps(Style: TVectArtMifStrokeStyle): Boolean;
begin
  Result := Style in [vssDotted, vssDashDot, vssDashDotDot,
    vssSparseDotted, vssLongDashDot];
end;

{ TVectArtLayer }

constructor TVectArtLayer.Create(AKind: TVectArtLayerKind;
  const AName: string);
begin
  inherited Create;
  FFilters := TObjectList<TScreenLayoutFilter>.Create(True);
  FTransform := TScreenLayoutTransform.Identity;
  FKind := AKind;
  FLocked := False;
  FName := AName;
  FOpacity := 1.0;
  FPaintStyle := TScreenLayoutPaintStyle.Solid(clBlack);
  FVisible := True;
end;

procedure TVectArtLayer.AddFilter(Filter: TScreenLayoutFilter);
begin
  if Filter = nil then
    raise EArgumentNilException.Create('Filter');
  FFilters.Add(Filter);
end;

procedure TVectArtLayer.ClearFilters;
begin
  FFilters.Clear;
end;

procedure TVectArtLayer.DeleteFilter(Index: Integer);
begin
  FFilters.Delete(Index);
end;

destructor TVectArtLayer.Destroy;
begin
  FFilters.Free;
  inherited Destroy;
end;

function TVectArtLayer.ExtractFilter(Index: Integer): TScreenLayoutFilter;
begin
  Result := FFilters.Extract(FFilters[Index]);
end;

function TVectArtLayer.GetFilter(Index: Integer): TScreenLayoutFilter;
begin
  Result := FFilters[Index];
end;

function TVectArtLayer.GetFilterCount: Integer;
begin
  Result := FFilters.Count;
end;

procedure TVectArtLayer.InsertFilter(Index: Integer;
  Filter: TScreenLayoutFilter);
begin
  if Filter = nil then
    raise EArgumentNilException.Create('Filter');
  FFilters.Insert(EnsureRange(Index, 0, FFilters.Count), Filter);
end;

procedure TVectArtLayer.MoveFilter(FromIndex, ToIndex: Integer);
begin
  FFilters.Move(FromIndex, EnsureRange(ToIndex, 0, FFilters.Count - 1));
end;

function TVectArtLayer.EditablePathVertices: TArray<TScreenLayoutVertex>;
begin
  Result := nil;
end;

procedure TVectArtLayer.AssignEditablePathVertices(
  const Value: TArray<TScreenLayoutVertex>);
begin
end;

function TVectArtLayer.SupportsPathEditing: Boolean;
begin
  Result := False;
end;

{ TVectArtCanvasLayer }

constructor TVectArtCanvasLayer.Create(AWidth, AHeight: Integer;
  AColor: TColor);
begin
  inherited Create(vlkCanvas, 'Canvas');
  FWidth := Max(AWidth, 1);
  FHeight := Max(AHeight, 1);
  FBackgroundColor := AColor;
  FTransparent := False;
end;

{ TVectArtRectangleLayer }

constructor TVectArtRectangleLayer.Create(const AName: string;
  const ABounds: TRectF; AFillColor: TColor);
begin
  inherited Create(vlkRectangle, AName);
  FBounds := ABounds;
  FFillColor := AFillColor;
  FRotationDegrees := 0.0;
end;

constructor TVectArtRectangleLayer.CreateWithKind(AKind: TVectArtLayerKind;
  const AName: string; const ABounds: TRectF; AFillColor: TColor);
begin
  inherited Create(AKind, AName);
  FBounds := ABounds;
  FFillColor := AFillColor;
  FRotationDegrees := 0.0;
end;

{ TScreenLayoutRoundedRectangleLayer }

constructor TScreenLayoutRoundedRectangleLayer.Create(const AName: string;
  const ABounds: TRectF; AFillColor: TColor;
  const ACornerRadii: TScreenLayoutCornerRadii);
begin
  inherited CreateWithKind(vlkRoundedRectangle, AName, ABounds, AFillColor);
  FCornerRadii := ClampScreenLayoutCornerRadii(ABounds, ACornerRadii);
end;

{ TScreenLayoutEllipseLayer }

constructor TScreenLayoutEllipseLayer.Create(const AName: string;
  const ABounds: TRectF; AFillColor: TColor);
begin
  inherited CreateWithKind(vlkEllipse, AName, ABounds, AFillColor);
end;

{ TScreenLayoutTextLayer }

constructor TScreenLayoutTextLayer.Create(const AName: string;
  const ABounds: TRectF; const AText, AFontFamily: string;
  AFontSize, AWrapWidth: Single; ATextColor: TColor);
begin
  CreateWithKind(vlkText, AName, ABounds, AText, AFontFamily, AFontSize,
    AWrapWidth, ATextColor);
end;

constructor TScreenLayoutTextLayer.CreateWithKind(AKind: TVectArtLayerKind;
  const AName: string; const ABounds: TRectF;
  const AText, AFontFamily: string; AFontSize, AWrapWidth: Single;
  ATextColor: TColor);
begin
  inherited CreateWithKind(AKind, AName, ABounds, ATextColor);
  FText := AText;
  FFontFamily := AFontFamily;
  FFontSize := Max(AFontSize, 1.0);
  FTransformMode := slttmUniformScale;
  FWrapWidth := Max(AWrapWidth, 0.0);
end;

procedure TScreenLayoutTextLayer.SetLetterSpacingRatio(Value: Single);
begin
  FLetterSpacingRatio := EnsureRange(Value,
    SCREEN_LAYOUT_TEXT_LETTER_SPACING_MIN,
    SCREEN_LAYOUT_TEXT_LETTER_SPACING_MAX);
end;

function TScreenLayoutTextLayer.GetIndividualLetterSpacingRatios:
  TArray<Single>;
begin
  Result := Copy(FIndividualLetterSpacingRatios);
end;

procedure TScreenLayoutTextLayer.SetIndividualLetterSpacingRatios(
  const Value: TArray<Single>);
var
  I: Integer;
begin
  SetLength(FIndividualLetterSpacingRatios, Length(Value));
  for I := 0 to High(Value) do
    FIndividualLetterSpacingRatios[I] := EnsureRange(Value[I],
      SCREEN_LAYOUT_TEXT_LETTER_SPACING_MIN,
      SCREEN_LAYOUT_TEXT_LETTER_SPACING_MAX);
end;

procedure TScreenLayoutTextLayer.SetLineSpacingRatio(Value: Single);
begin
  FLineSpacingRatio := EnsureRange(Value,
    SCREEN_LAYOUT_TEXT_LINE_SPACING_MIN,
    SCREEN_LAYOUT_TEXT_LINE_SPACING_MAX);
end;

procedure TScreenLayoutTextLayer.SetText(const Value: string);
begin
  if FText <> Value then
    SetLength(FIndividualLetterSpacingRatios, 0);
  FText := Value;
end;

function NormalizeScreenLayoutTextPathText(const Value: string): string;
begin
  Result := StringReplace(Value, #13#10, ' ', [rfReplaceAll]);
  Result := StringReplace(Result, #13, ' ', [rfReplaceAll]);
  Result := StringReplace(Result, #10, ' ', [rfReplaceAll]);
end;

{ TScreenLayoutTextPathLayer }

constructor TScreenLayoutTextPathLayer.Create(const AName: string;
  const ABounds: TRectF; const AText, AFontFamily: string;
  AFontSize, AWrapWidth: Single; ATextColor: TColor;
  const AVertices: TArray<TScreenLayoutVertex>);
begin
  inherited CreateWithKind(vlkTextPath, AName, ABounds, AText, AFontFamily,
    AFontSize, AWrapWidth, ATextColor);
  FAttachment := sltpaBottom;
  LetterSpacingRatio := 0;
  IndividualLetterSpacingRatios := nil;
  CharacterPathOffsets := nil;
  CharacterPositionManual := nil;
  CharacterScales := nil;
  WrapWidth := 0;
  SetText(AText);
  AssignEditablePathVertices(AVertices);
end;

procedure TScreenLayoutTextPathLayer.SetText(const Value: string);
var
  NormalizedValue: string;
begin
  NormalizedValue := NormalizeScreenLayoutTextPathText(Value);
  if Text <> NormalizedValue then
  begin
    SetLength(FCharacterPathOffsets, 0);
    SetLength(FCharacterPositionManual, 0);
    SetLength(FCharacterScales, 0);
  end;
  inherited SetText(NormalizedValue);
end;

function TScreenLayoutTextPathLayer.GetCharacterPathOffsets:
  TArray<Single>;
begin
  Result := Copy(FCharacterPathOffsets);
end;

function TScreenLayoutTextPathLayer.GetCharacterScales: TArray<Single>;
begin
  Result := Copy(FCharacterScales);
end;

function TScreenLayoutTextPathLayer.GetCharacterPositionManual:
  TArray<Boolean>;
begin
  Result := Copy(FCharacterPositionManual);
end;

procedure TScreenLayoutTextPathLayer.SetCharacterPathOffsets(
  const Value: TArray<Single>);
begin
  FCharacterPathOffsets := Copy(Value);
end;

procedure TScreenLayoutTextPathLayer.SetCharacterPositionManual(
  const Value: TArray<Boolean>);
begin
  FCharacterPositionManual := Copy(Value);
end;

procedure TScreenLayoutTextPathLayer.SetCharacterScales(
  const Value: TArray<Single>);
var
  I: Integer;
begin
  SetLength(FCharacterScales, Length(Value));
  for I := 0 to High(Value) do
    FCharacterScales[I] := EnsureRange(Value[I],
      SCREEN_LAYOUT_TEXT_PATH_CHARACTER_SCALE_MIN,
      SCREEN_LAYOUT_TEXT_PATH_CHARACTER_SCALE_MAX);
end;

function TScreenLayoutTextPathLayer.EditablePathVertices:
  TArray<TScreenLayoutVertex>;
begin
  Result := Copy(FVertices);
end;

procedure TScreenLayoutTextPathLayer.AssignEditablePathVertices(
  const Value: TArray<TScreenLayoutVertex>);
begin
  FVertices := Copy(Value);
end;

function TScreenLayoutTextPathLayer.SupportsPathEditing: Boolean;
begin
  Result := True;
end;

{ TScreenLayoutRectangleLineLayer }

constructor TScreenLayoutRectangleLineLayer.Create(const AName: string;
  const ABounds: TRectF);
begin
  CreateWithKind(vlkRectangleLine, AName, ABounds);
end;

constructor TScreenLayoutRectangleLineLayer.CreateWithKind(
  AKind: TVectArtLayerKind; const AName: string; const ABounds: TRectF);
begin
  inherited Create(AKind, AName);
  FBounds := ABounds;
  FRotationDegrees := 0.0;
  FStrokeColor := clBlack;
  FStrokeStyle := vssSolid;
  FStrokeWidth := 1.0;
end;

{ TScreenLayoutRoundedRectangleLineLayer }

constructor TScreenLayoutRoundedRectangleLineLayer.Create(
  const AName: string; const ABounds: TRectF;
  const ACornerRadii: TScreenLayoutCornerRadii);
begin
  inherited CreateWithKind(vlkRoundedRectangleLine, AName, ABounds);
  FCornerRadii := ClampScreenLayoutCornerRadii(ABounds, ACornerRadii);
end;

{ TScreenLayoutEllipseLineLayer }

constructor TScreenLayoutEllipseLineLayer.Create(const AName: string;
  const ABounds: TRectF);
begin
  inherited CreateWithKind(vlkEllipseLine, AName, ABounds);
end;

{ TScreenLayoutArcLayer }

constructor TScreenLayoutArcLayer.Create(const AName: string;
  const ABounds: TRectF);
begin
  inherited Create(vlkArc, AName);
  FBounds := ABounds;
  FLineCap := vlcSquare;
  FRotationDegrees := 0.0;
  FStartAngleDegrees := 180.0;
  FStrokeColor := clBlack;
  FStrokeStyle := vssSolid;
  FStrokeWidth := 1.0;
  FSweepAngleDegrees := 180.0;
end;

{ TScreenLayoutEllipseArcShapeLayer }

constructor TScreenLayoutEllipseArcShapeLayer.Create(const AName: string;
  const ABounds: TRectF; AFillColor: TColor);
begin
  inherited CreateWithKind(vlkEllipseArcShape, AName, ABounds, AFillColor);
  FStartAngleDegrees := 180.0;
  FSweepAngleDegrees := 180.0;
end;

{ TVectArtPathLayer }

constructor TVectArtPathLayer.Create(const AName: string;
  const AVertices: TArray<TScreenLayoutVertex>; AClosed: Boolean);
begin
  inherited Create(vlkPath, AName);
  SetVertices(AVertices);
  FClosed := AClosed;
  FLineCap := vlcSquare;
  FStrokeColor := clBlack;
  FMifStrokeStyle := vssSolid;
  FStrokeWidth := 1.0;
end;

function TVectArtPathLayer.GetVertices: TArray<TScreenLayoutVertex>;
begin
  Result := Copy(FVertices);
end;

function TVectArtPathLayer.GetWidthPoints:
  TArray<TScreenLayoutStrokeWidthPoint>;
begin
  Result := Copy(FWidthPoints);
end;

procedure TVectArtPathLayer.SetVertices(
  const Value: TArray<TScreenLayoutVertex>);
begin
  FVertices := Copy(Value);
end;

procedure TVectArtPathLayer.SetWidthPoints(
  const Value: TArray<TScreenLayoutStrokeWidthPoint>);
begin
  FWidthPoints := Copy(Value);
end;

function TVectArtPathLayer.EditablePathVertices:
  TArray<TScreenLayoutVertex>;
begin
  Result := Vertices;
end;

procedure TVectArtPathLayer.AssignEditablePathVertices(
  const Value: TArray<TScreenLayoutVertex>);
begin
  Vertices := Value;
end;

function TVectArtPathLayer.SupportsPathEditing: Boolean;
begin
  Result := True;
end;

{ TScreenLayoutShapeLayer }

constructor TScreenLayoutShapeLayer.Create(const AName: string;
  const AContours: TArray<TScreenLayoutContour>);
begin
  inherited Create(vlkShape, AName);
  SetContours(AContours);
  FFillColor := clWhite;
  FFillRule := slfrEvenOdd;
  FStrokeColor := clBlack;
  FStrokeStyle := vssSolid;
  FStrokeWidth := 0.0;
end;

function TScreenLayoutShapeLayer.GetContours: TArray<TScreenLayoutContour>;
begin
  Result := CopyShapeContours(FContours);
end;

function TScreenLayoutShapeLayer.GetContourCount: Integer;
begin
  Result := Length(FContours);
end;

procedure TScreenLayoutShapeLayer.SetContours(
  const Value: TArray<TScreenLayoutContour>);
begin
  ValidateShapeContours(Value);
  FContours := CopyShapeContours(Value);
end;

{ TVectArtImageLayer }

constructor TVectArtImageLayer.Create(const AName: string;
  const APngData: TBytes; const APoints: TVectArtImagePoints;
  ASourceKind: TVectArtImageSourceKind; const ASourceFileName: string);
begin
  inherited Create(vlkImage, AName);
  FPngData := Copy(APngData);
  FPoints := APoints;
  FSourceFileName := ASourceFileName;
  FSourceKind := ASourceKind;
end;

{ TVectArtDocument }

// 編集対象となる用紙とオブジェクトレイヤーを一元管理する。
// レイヤー配列の先頭を最背面、末尾を最前面とする。
unit ScreenLayoutDocument;

interface

uses
  System.Classes, System.Generics.Collections, System.SysUtils, System.Types,
  Vcl.Graphics, ScreenLayoutFilters, ScreenLayoutPaintStyles,
  ScreenLayoutProjectiveTransform;

const
  SCREEN_LAYOUT_TEXT_PATH_CHARACTER_SCALE_MIN = 0.1;
  SCREEN_LAYOUT_TEXT_PATH_CHARACTER_SCALE_MAX = 10.0;
  SCREEN_LAYOUT_TEXT_LETTER_SPACING_MIN = -0.5;
  SCREEN_LAYOUT_TEXT_LETTER_SPACING_MAX = 1.0;
  SCREEN_LAYOUT_TEXT_LINE_SPACING_MIN = -0.5;
  SCREEN_LAYOUT_TEXT_LINE_SPACING_MAX = 3.0;

type
  TScreenLayoutTextAlignment = (sltaTopLeft, sltaTopCenter,
    sltaTopRight, sltaMiddleLeft, sltaMiddleCenter, sltaMiddleRight,
    sltaBottomLeft, sltaBottomCenter, sltaBottomRight);
  TScreenLayoutTextPathAttachment = (sltpaBottom, sltpaTop, sltpaLeft,
    sltpaRight);
  TScreenLayoutTextTransformMode = (slttmUniformScale, slttmFrameFit);

  TVectArtLayerKind = (vlkCanvas, vlkRectangle, vlkRoundedRectangle,
    vlkPath, vlkImage, vlkShape, vlkEllipse, vlkArc, vlkRectangleLine,
    vlkRoundedRectangleLine, vlkEllipseLine, vlkEllipseArcShape, vlkText,
    vlkTextPath, vlkGroup);
  TVectArtImageSourceKind = (visImage, visLogo);
  TVectArtImagePoints = array[0..3] of TPointF;
  // WebArt Designerの線種コンボとMIF vector stroke style 0..8を同順で保持する。
  TVectArtMifStrokeStyle = (vssSolid, vssDotted, vssShortDash, vssDashDot,
    vssDashDotDot, vssSparseDotted, vssMediumDash, vssLongDashDot,
    vssLongDash);
  // 線端を四角、丸、先端角90度の三角から選ぶ。
  TVectArtLineCap = (vlcSquare, vlcRound, vlcTriangle);
  // Path中心線の周囲を基準線幅一定または幅プロファイルで描く。
  TScreenLayoutStrokeWidthMode = (slwmUniform, slwmVariable);
  // 各頂点から次頂点へ向かう閉輪郭区間の表現形式。
  TScreenLayoutSegmentKind = (slskLine, slskCubicBezier);
  // Shape編集時にユーザーが選ぶ頂点の接続形式。
  TScreenLayoutVertexKind = (slvkSharp, slvkBezier);
  // 穴や重複輪郭を含むShapeの内外判定規則。
  TScreenLayoutFillRule = (slfrEvenOdd, slfrNonZero);

  TScreenLayoutVertex = record
    Position: TPointF;              // 頂点のドキュメント座標。
    IncomingControl: TPointF;       // 頂点から入力側制御点への相対座標。
    OutgoingControl: TPointF;       // 頂点から出力側制御点への相対座標。
    OutgoingSegment: TScreenLayoutSegmentKind; // 次頂点までの区間種別。
    Kind: TScreenLayoutVertexKind;  // 鋭角または滑らかなベジェ接続。
  end;

  TScreenLayoutStrokeWidthPoint = record
    Offset: Single;     // 中心Path全長に対する0..1の位置。
    LeftScale: Single;  // 基準線幅の半分に対する進行方向左側の倍率。
    RightScale: Single; // 基準線幅の半分に対する進行方向右側の倍率。
  end;

  TScreenLayoutContour = record
    Vertices: TArray<TScreenLayoutVertex>; // 終端から先頭へ閉じる頂点列。
    // 閉輪郭の区間数を返す。終端から先頭への区間も1本に数える。
    function SegmentCount: Integer;
  end;
  TVectArtLayer = class
  private
    FFilters: TObjectList<TScreenLayoutFilter>;
    FFlipHorizontal: Boolean;
    FFlipVertical: Boolean;
    FKind: TVectArtLayerKind;
    FLocked: Boolean;
    FName: string;
    FOpacity: Single;
    FPaintStyle: TScreenLayoutPaintStyle;
    FVisible: Boolean;
    FTransform: TScreenLayoutTransform;
    function GetFilter(Index: Integer): TScreenLayoutFilter;
    function GetFilterCount: Integer;
  protected
    constructor Create(AKind: TVectArtLayerKind; const AName: string);
  public
    destructor Destroy; override;
    procedure AddFilter(Filter: TScreenLayoutFilter);
    procedure ClearFilters;
    procedure DeleteFilter(Index: Integer);
    function ExtractFilter(Index: Integer): TScreenLayoutFilter;
    procedure InsertFilter(Index: Integer; Filter: TScreenLayoutFilter);
    procedure MoveFilter(FromIndex, ToIndex: Integer);
    // Pathと文字パスが共有する頂点編集対象を返す。非対応レイヤーではnilを返す。
    function EditablePathVertices: TArray<TScreenLayoutVertex>; virtual;
    // Path編集で更新された頂点列を受け取る。非対応レイヤーでは何もしない。
    procedure AssignEditablePathVertices(
      const Value: TArray<TScreenLayoutVertex>); virtual;
    // 既存Path編集処理を利用できるレイヤーならTrueを返す。
    function SupportsPathEditing: Boolean; virtual;
    property FilterCount: Integer read GetFilterCount;
    property Filters[Index: Integer]: TScreenLayoutFilter read GetFilter;
    // 文字など座標だけでは鏡像を表せない内容を、ローカル中心で反転する状態。
    property FlipHorizontal: Boolean read FFlipHorizontal write FFlipHorizontal;
    property FlipVertical: Boolean read FFlipVertical write FFlipVertical;
    property Kind: TVectArtLayerKind read FKind;
    property Locked: Boolean read FLocked write FLocked;
    property Name: string read FName write FName;
    property Opacity: Single read FOpacity write FOpacity;
    // レイヤーの主色（塗り、または線）へ適用する共通描画スタイル。
    property PaintStyle: TScreenLayoutPaintStyle read FPaintStyle
      write FPaintStyle;
    property Visible: Boolean read FVisible write FVisible;
    // 元の編集データを保ったまま表示へ適用する射影変換。
    property Transform: TScreenLayoutTransform read FTransform write FTransform;
  end;

  // 複数レイヤーを積層順のまま所有する。子の座標はDocument座標のまま保持する。
  TScreenLayoutGroupLayer = class(TVectArtLayer)
  private
    FChildren: TObjectList<TVectArtLayer>;
    function GetChild(Index: Integer): TVectArtLayer;
    function GetChildCount: Integer;
  public
    constructor Create(const AName: string);
    destructor Destroy; override;
    procedure AddChild(Layer: TVectArtLayer);
    function ExtractChild(Index: Integer): TVectArtLayer;
    procedure InsertChild(Index: Integer; Layer: TVectArtLayer);
    property ChildCount: Integer read GetChildCount;
    property Children[Index: Integer]: TVectArtLayer read GetChild; default;
  end;

  TVectArtCanvasLayer = class(TVectArtLayer)
  private
    FBackgroundColor: TColor;
    FHeight: Integer;
    FTransparent: Boolean;
    FWidth: Integer;
  public
    constructor Create(AWidth, AHeight: Integer; AColor: TColor);
    property BackgroundColor: TColor read FBackgroundColor
      write FBackgroundColor;
    property Height: Integer read FHeight write FHeight;
    property Transparent: Boolean read FTransparent write FTransparent;
    property Width: Integer read FWidth write FWidth;
  end;

  TVectArtRectangleLayer = class(TVectArtLayer)
  private
    FBounds: TRectF;
    FFillColor: TColor;
    FRotationDegrees: Single;
  protected
    constructor CreateWithKind(AKind: TVectArtLayerKind;
      const AName: string; const ABounds: TRectF; AFillColor: TColor);
  public
    constructor Create(const AName: string; const ABounds: TRectF;
      AFillColor: TColor);
    property Bounds: TRectF read FBounds write FBounds;
    property FillColor: TColor read FFillColor write FFillColor;
    property RotationDegrees: Single read FRotationDegrees
      write FRotationDegrees;
  end;

  TVectArtRectangleData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;                         // 回転前の基本矩形。
    FillColor: TColor;                      // 内部の塗り色。
    PaintStyle: TScreenLayoutPaintStyle;    // 単色以外を含む内部の描画スタイル。
    Locked: Boolean;                        // 編集を禁止する状態。
    Name: string;                           // レイヤー一覧の表示名。
    Opacity: Single;                        // 0.0..1.0のレイヤー不透明度。
    RotationDegrees: Single;                // 中心回りの時計回り角度。
    Visible: Boolean;                       // 描画対象に含める状態。
  end;

  TScreenLayoutCornerRadii = record
    TopLeft: Single;     // 左上隅の円弧半径。
    TopRight: Single;    // 右上隅の円弧半径。
    BottomRight: Single; // 右下隅の円弧半径。
    BottomLeft: Single;  // 左下隅の円弧半径。
  end;

  TScreenLayoutRoundedRectangleLayer = class(TVectArtRectangleLayer)
  private
    FCornerRadii: TScreenLayoutCornerRadii;
  public
    constructor Create(const AName: string; const ABounds: TRectF;
      AFillColor: TColor; const ACornerRadii: TScreenLayoutCornerRadii);
    property CornerRadii: TScreenLayoutCornerRadii read FCornerRadii
      write FCornerRadii;
  end;

  TScreenLayoutRoundedRectangleData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;                         // 回転前の基本矩形。
    CornerRadii: TScreenLayoutCornerRadii; // 左上から時計回りの角丸半径。
    FillColor: TColor;                      // 内部の塗り色。
    PaintStyle: TScreenLayoutPaintStyle;    // 単色以外を含む内部の描画スタイル。
    Locked: Boolean;                        // 編集を禁止する状態。
    Name: string;                           // レイヤー一覧の表示名。
    Opacity: Single;                        // 0.0..1.0のレイヤー不透明度。
    RotationDegrees: Single;                // 中心回りの時計回り角度。
    Visible: Boolean;                       // 描画対象に含める状態。
  end;

  TScreenLayoutEllipseLayer = class(TVectArtRectangleLayer)
  public
    constructor Create(const AName: string; const ABounds: TRectF;
      AFillColor: TColor);
  end;

  TScreenLayoutEllipseData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;          // 回転前の楕円へ外接する基本矩形。
    FillColor: TColor;       // 楕円内部の塗り色。
    PaintStyle: TScreenLayoutPaintStyle; // 単色以外を含む内部の描画スタイル。
    Locked: Boolean;         // 編集を禁止する状態。
    Name: string;            // レイヤー一覧の表示名。
    Opacity: Single;         // 0.0..1.0のレイヤー不透明度。
    RotationDegrees: Single; // 楕円中心回りの時計回り角度。
    Visible: Boolean;        // 描画対象に含める状態。
  end;

  TScreenLayoutTextLayer = class(TVectArtRectangleLayer)
  private
    FAlignment: TScreenLayoutTextAlignment;
    FFontFamily: string;
    FFontSize: Single;
    FFontStyle: TFontStyles;
    FIndividualLetterSpacingRatios: TArray<Single>;
    FLetterSpacingRatio: Single;
    FLineSpacingRatio: Single;
    FText: string;
    FTransformMode: TScreenLayoutTextTransformMode;
    FWrapWidth: Single;
    function GetIndividualLetterSpacingRatios: TArray<Single>;
    procedure SetIndividualLetterSpacingRatios(
      const Value: TArray<Single>);
    procedure SetLetterSpacingRatio(Value: Single);
    procedure SetLineSpacingRatio(Value: Single);
  protected
    procedure SetText(const Value: string); virtual;
    constructor CreateWithKind(AKind: TVectArtLayerKind;
      const AName: string; const ABounds: TRectF;
      const AText, AFontFamily: string; AFontSize, AWrapWidth: Single;
      ATextColor: TColor);
  public
    constructor Create(const AName: string; const ABounds: TRectF;
      const AText, AFontFamily: string; AFontSize, AWrapWidth: Single;
      ATextColor: TColor);
    property Alignment: TScreenLayoutTextAlignment read FAlignment
      write FAlignment;
    property FontFamily: string read FFontFamily write FFontFamily;
    property FontSize: Single read FFontSize write FFontSize;
    property FontStyle: TFontStyles read FFontStyle write FFontStyle;
    property IndividualLetterSpacingRatios: TArray<Single>
      read GetIndividualLetterSpacingRatios
      write SetIndividualLetterSpacingRatios;
    property LetterSpacingRatio: Single read FLetterSpacingRatio
      write SetLetterSpacingRatio;
    property LineSpacingRatio: Single read FLineSpacingRatio
      write SetLineSpacingRatio;
    property Text: string read FText write SetText;
    property TransformMode: TScreenLayoutTextTransformMode
      read FTransformMode write FTransformMode;
    property WrapWidth: Single read FWrapWidth write FWrapWidth;
  end;

  // 文字書式と、指定した文字セル面を沿わせる開いた連続線を1レイヤーに保持する。
  TScreenLayoutTextPathLayer = class(TScreenLayoutTextLayer)
  private
    FAttachment: TScreenLayoutTextPathAttachment;
    FCharacterPathOffsets: TArray<Single>;
    FCharacterPositionManual: TArray<Boolean>;
    FCharacterScales: TArray<Single>;
    FVertices: TArray<TScreenLayoutVertex>;
    function GetCharacterPathOffsets: TArray<Single>;
    function GetCharacterPositionManual: TArray<Boolean>;
    function GetCharacterScales: TArray<Single>;
    procedure SetCharacterPathOffsets(const Value: TArray<Single>);
    procedure SetCharacterPositionManual(const Value: TArray<Boolean>);
    procedure SetCharacterScales(const Value: TArray<Single>);
  protected
    procedure SetText(const Value: string); override;
  public
    // 文字書式と表示枠に加え、文字の基準線となる開いたPathを複製して保持する。
    constructor Create(const AName: string; const ABounds: TRectF;
      const AText, AFontFamily: string; AFontSize, AWrapWidth: Single;
      ATextColor: TColor; const AVertices: TArray<TScreenLayoutVertex>);
    // 内包Pathの独立した頂点配列を共通Path編集処理へ返す。
    function EditablePathVertices: TArray<TScreenLayoutVertex>; override;
    // 共通Path編集処理から受け取った頂点列を内包Pathへ複製する。
    procedure AssignEditablePathVertices(
      const Value: TArray<TScreenLayoutVertex>); override;
    // このレイヤーが共通Path編集処理を利用できることを返す。
    function SupportsPathEditing: Boolean; override;
    property Attachment: TScreenLayoutTextPathAttachment read FAttachment
      write FAttachment;
    property CharacterPathOffsets: TArray<Single>
      read GetCharacterPathOffsets write SetCharacterPathOffsets;
    property CharacterPositionManual: TArray<Boolean>
      read GetCharacterPositionManual write SetCharacterPositionManual;
    property CharacterScales: TArray<Single> read GetCharacterScales
      write SetCharacterScales;
  end;

  TScreenLayoutTextData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Alignment: TScreenLayoutTextAlignment; // 枠内の上中下と左中央右を組み合わせた配置。
    TextPathAttachment: TScreenLayoutTextPathAttachment; // Pathへ接触させる文字セルの面。
    Bounds: TRectF;          // 文字の組版実寸または変形後の表示範囲。
    CharacterPathOffsets: TArray<Single>; // 文字パスの標準位置からPath方向へずらす距離。
    CharacterPositionManual: TArray<Boolean>; // 手動位置を自動衝突補正から除外する文字単位フラグ。
    CharacterScales: TArray<Single>; // 文字パスの各文字へ適用する個別の均等倍率。
    FontFamily: string;      // Skiaへ渡す優先フォントファミリー。
    FontSize: Single;        // 変形前の文書座標単位フォントサイズ。
    FontStyle: TFontStyles;  // 太字、斜体、下線、取り消し線の組み合わせ。
    IndividualLetterSpacingRatios: TArray<Single>; // 各文字境界へ加える個別字間比率。
    LetterSpacingRatio: Single; // 文字サイズを1.0とする字間の加算比率。
    LineSpacingRatio: Single;   // 文字サイズを1.0とする行間の加算比率。
    Locked: Boolean;         // 編集を禁止する状態。
    Name: string;            // レイヤー一覧の表示名。
    Opacity: Single;         // 0.0..1.0のレイヤー不透明度。
    RotationDegrees: Single; // 中心回りの時計回り角度。
    Text: string;            // 明示改行を含むUnicode文字列。
    TextColor: TColor;       // 本文色。基底のFillColorと同じ値を保持する。
    PaintStyle: TScreenLayoutPaintStyle; // 本文へ適用する共通描画スタイル。
    TransformMode: TScreenLayoutTextTransformMode; // 枠変形時の縦横比拘束方式。
    Visible: Boolean;        // 描画対象に含める状態。
    WrapWidth: Single;       // 入力時の折り返し幅。0は明示改行だけを使用する自動幅。
  end;

  TScreenLayoutRectangleLineLayer = class(TVectArtLayer)
  private
    FBounds: TRectF;
    FRotationDegrees: Single;
    FStrokeColor: TColor;
    FStrokeStyle: TVectArtMifStrokeStyle;
    FStrokeWidth: Single;
  protected
    constructor CreateWithKind(AKind: TVectArtLayerKind;
      const AName: string; const ABounds: TRectF);
  public
    constructor Create(const AName: string; const ABounds: TRectF);
    property Bounds: TRectF read FBounds write FBounds;
    property RotationDegrees: Single read FRotationDegrees write FRotationDegrees;
    property StrokeColor: TColor read FStrokeColor write FStrokeColor;
    property StrokeStyle: TVectArtMifStrokeStyle read FStrokeStyle write FStrokeStyle;
    property StrokeWidth: Single read FStrokeWidth write FStrokeWidth;
  end;

  TScreenLayoutRectangleLineData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;          // 回転前の四角線へ外接する基本矩形。
    Locked: Boolean;         // 編集を禁止する状態。
    Name: string;            // レイヤー一覧の表示名。
    Opacity: Single;         // 0.0..1.0のレイヤー不透明度。
    RotationDegrees: Single; // 中心回りの時計回り角度。
    StrokeColor: TColor;     // 四辺へ適用する線色。
    PaintStyle: TScreenLayoutPaintStyle; // 四辺へ適用する共通描画スタイル。
    StrokeStyle: TVectArtMifStrokeStyle; // 四辺へ適用する線パターン。
    StrokeWidth: Single;     // 四辺へ適用する線幅。
    Visible: Boolean;        // 描画対象に含める状態。
  end;

  TScreenLayoutRoundedRectangleLineLayer = class(
    TScreenLayoutRectangleLineLayer)
  private
    FCornerRadii: TScreenLayoutCornerRadii;
  public
    constructor Create(const AName: string; const ABounds: TRectF;
      const ACornerRadii: TScreenLayoutCornerRadii);
    property CornerRadii: TScreenLayoutCornerRadii read FCornerRadii
      write FCornerRadii;
  end;

  TScreenLayoutRoundedRectangleLineData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;
    CornerRadii: TScreenLayoutCornerRadii;
    Locked: Boolean;
    Name: string;
    Opacity: Single;
    RotationDegrees: Single;
    StrokeColor: TColor;
    PaintStyle: TScreenLayoutPaintStyle;
    StrokeStyle: TVectArtMifStrokeStyle;
    StrokeWidth: Single;
    Visible: Boolean;
  end;

  TScreenLayoutEllipseLineLayer = class(TScreenLayoutRectangleLineLayer)
  public
    constructor Create(const AName: string; const ABounds: TRectF);
  end;

  TScreenLayoutEllipseLineData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;
    Locked: Boolean;
    Name: string;
    Opacity: Single;
    RotationDegrees: Single;
    StrokeColor: TColor;
    PaintStyle: TScreenLayoutPaintStyle;
    StrokeStyle: TVectArtMifStrokeStyle;
    StrokeWidth: Single;
    Visible: Boolean;
  end;

  TScreenLayoutArcLayer = class(TVectArtLayer)
  private
    FBounds: TRectF;
    FLineCap: TVectArtLineCap;
    FRotationDegrees: Single;
    FStartAngleDegrees: Single;
    FStrokeColor: TColor;
    FStrokeStyle: TVectArtMifStrokeStyle;
    FStrokeWidth: Single;
    FSweepAngleDegrees: Single;
  public
    constructor Create(const AName: string; const ABounds: TRectF);
    property Bounds: TRectF read FBounds write FBounds;
    property LineCap: TVectArtLineCap read FLineCap write FLineCap;
    property RotationDegrees: Single read FRotationDegrees write FRotationDegrees;
    property StartAngleDegrees: Single read FStartAngleDegrees write FStartAngleDegrees;
    property StrokeColor: TColor read FStrokeColor write FStrokeColor;
    property StrokeStyle: TVectArtMifStrokeStyle read FStrokeStyle write FStrokeStyle;
    property StrokeWidth: Single read FStrokeWidth write FStrokeWidth;
    property SweepAngleDegrees: Single read FSweepAngleDegrees write FSweepAngleDegrees;
  end;

  TScreenLayoutArcData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;            // 回転前の基礎楕円へ外接する基本矩形。
    LineCap: TVectArtLineCap;  // 開いた円弧の両端形状。
    Locked: Boolean;           // 編集を禁止する状態。
    Name: string;              // レイヤー一覧の表示名。
    Opacity: Single;           // 0.0..1.0のレイヤー不透明度。
    RotationDegrees: Single;   // 基礎楕円中心回りの時計回り角度。
    StartAngleDegrees: Single; // 基礎楕円の右向きを0度とする開始角。
    StrokeColor: TColor;       // 円弧の線色。
    PaintStyle: TScreenLayoutPaintStyle; // 円弧へ適用する共通描画スタイル。
    StrokeStyle: TVectArtMifStrokeStyle; // 円弧の線パターン。
    StrokeWidth: Single;       // 円弧の線幅。
    SweepAngleDegrees: Single; // 開始角から時計回りへ進む角度。
    Visible: Boolean;          // 描画対象に含める状態。
  end;

  TScreenLayoutEllipseArcShapeLayer = class(TVectArtRectangleLayer)
  private
    FStartAngleDegrees: Single;
    FSweepAngleDegrees: Single;
  public
    constructor Create(const AName: string; const ABounds: TRectF;
      AFillColor: TColor);
    property StartAngleDegrees: Single read FStartAngleDegrees
      write FStartAngleDegrees;
    property SweepAngleDegrees: Single read FSweepAngleDegrees
      write FSweepAngleDegrees;
  end;

  TScreenLayoutEllipseArcShapeData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Bounds: TRectF;
    FillColor: TColor;
    PaintStyle: TScreenLayoutPaintStyle;
    Locked: Boolean;
    Name: string;
    Opacity: Single;
    RotationDegrees: Single;
    StartAngleDegrees: Single;
    SweepAngleDegrees: Single;
    Visible: Boolean;
  end;

  TVectArtPathLayer = class(TVectArtLayer)
  private
    FClosed: Boolean;
    FLineCap: TVectArtLineCap;
    FStrokeColor: TColor;
    FMifStrokeStyle: TVectArtMifStrokeStyle;
    FStrokeWidth: Single;
    FVertices: TArray<TScreenLayoutVertex>;
    FWidthPoints: TArray<TScreenLayoutStrokeWidthPoint>;
    function GetVertices: TArray<TScreenLayoutVertex>;
    function GetWidthPoints: TArray<TScreenLayoutStrokeWidthPoint>;
    procedure SetVertices(const Value: TArray<TScreenLayoutVertex>);
    procedure SetWidthPoints(
      const Value: TArray<TScreenLayoutStrokeWidthPoint>);
  public
    constructor Create(const AName: string;
      const AVertices: TArray<TScreenLayoutVertex>; AClosed: Boolean);
    function EditablePathVertices: TArray<TScreenLayoutVertex>; override;
    procedure AssignEditablePathVertices(
      const Value: TArray<TScreenLayoutVertex>); override;
    function SupportsPathEditing: Boolean; override;
    property Closed: Boolean read FClosed write FClosed;
    property LineCap: TVectArtLineCap read FLineCap write FLineCap;
    property StrokeColor: TColor read FStrokeColor write FStrokeColor;
    property MifStrokeStyle: TVectArtMifStrokeStyle read FMifStrokeStyle
      write FMifStrokeStyle;
    property StrokeWidth: Single read FStrokeWidth write FStrokeWidth;
    property Vertices: TArray<TScreenLayoutVertex> read GetVertices
      write SetVertices;
    property WidthPoints: TArray<TScreenLayoutStrokeWidthPoint>
      read GetWidthPoints write SetWidthPoints;
  end;

  TVectArtPathData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Closed: Boolean;                        // 終点と始点を閉じる状態。
    LineCap: TVectArtLineCap;               // 開いたPathの線端形状。
    Locked: Boolean;                        // 編集を禁止する状態。
    Name: string;                           // レイヤー一覧の表示名。
    Opacity: Single;                        // 0.0..1.0のレイヤー不透明度。
    StrokeColor: TColor;                    // 開いたPathの線色。
    PaintStyle: TScreenLayoutPaintStyle;    // Pathへ適用する共通描画スタイル。
    MifStrokeStyle: TVectArtMifStrokeStyle; // 開いたPathの線パターン。
    StrokeWidth: Single;                    // 開いたPathの線幅。
    Vertices: TArray<TScreenLayoutVertex>;  // 開いたPathを構成するアンカーと区間情報。
    WidthPoints: TArray<TScreenLayoutStrokeWidthPoint>; // 省略時は全区間が基準線幅。
    Visible: Boolean;                       // 描画対象に含める状態。
  end;

  TScreenLayoutShapeLayer = class(TVectArtLayer)
  private
    FContours: TArray<TScreenLayoutContour>;
    FFillColor: TColor;
    FFillRule: TScreenLayoutFillRule;
    FStrokeColor: TColor;
    FStrokeStyle: TVectArtMifStrokeStyle;
    FStrokeWidth: Single;
    function GetContourCount: Integer;
    function GetContours: TArray<TScreenLayoutContour>;
    procedure SetContours(const Value: TArray<TScreenLayoutContour>);
  public
    constructor Create(const AName: string;
      const AContours: TArray<TScreenLayoutContour>);
    property Contours: TArray<TScreenLayoutContour> read GetContours
      write SetContours;
    property ContourCount: Integer read GetContourCount;
    property FillColor: TColor read FFillColor write FFillColor;
    property FillRule: TScreenLayoutFillRule read FFillRule write FFillRule;
    property StrokeColor: TColor read FStrokeColor write FStrokeColor;
    property StrokeStyle: TVectArtMifStrokeStyle read FStrokeStyle
      write FStrokeStyle;
    property StrokeWidth: Single read FStrokeWidth write FStrokeWidth;
  end;

  TScreenLayoutShapeData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Contours: TArray<TScreenLayoutContour>; // 外周、穴、分離領域を含む閉輪郭群。
    FillColor: TColor;                      // Even-Odd等の規則で塗る色。
    PaintStyle: TScreenLayoutPaintStyle;    // 主となる塗りへ適用する描画スタイル。
    FillRule: TScreenLayoutFillRule;        // 複数輪郭の内外判定規則。
    Locked: Boolean;                        // 編集を禁止する状態。
    Name: string;                           // レイヤー一覧の表示名。
    Opacity: Single;                        // 0.0..1.0のレイヤー不透明度。
    StrokeColor: TColor;                    // 全輪郭へ適用する縁取り色。
    StrokeStyle: TVectArtMifStrokeStyle;    // 全輪郭へ適用する線パターン。
    StrokeWidth: Single;                    // 0の場合は縁取りなし。
    Visible: Boolean;                       // 描画対象に含める状態。
  end;

  TVectArtImageLayer = class(TVectArtLayer)
  private
    FPngData: TBytes;
    FPoints: TVectArtImagePoints;
    FSourceFileName: string;
    FSourceKind: TVectArtImageSourceKind;
  public
    constructor Create(const AName: string; const APngData: TBytes;
      const APoints: TVectArtImagePoints; ASourceKind: TVectArtImageSourceKind;
      const ASourceFileName: string = '');
    property PngData: TBytes read FPngData;
    property Points: TVectArtImagePoints read FPoints write FPoints;
    property SourceFileName: string read FSourceFileName;
    property SourceKind: TVectArtImageSourceKind read FSourceKind;
  end;

  TVectArtImageData = record
    Transform: TArray<Double>; // 復元時にも保持する表示変形。未設定は恒等変換。
    Locked: Boolean;                     // 編集を禁止する状態。
    Name: string;                        // レイヤー一覧の表示名。
    Opacity: Single;                     // 0.0..1.0のレイヤー不透明度。
    PngData: TBytes;                     // Skiaが読める符号化画像の全バイト。名称は旧形式互換。
    Points: TVectArtImagePoints;         // 左上から時計回りの配置4頂点。
    SourceFileName: string;              // JSONから参照する画像ファイルパス。
    SourceKind: TVectArtImageSourceKind; // MIF由来のimage／logo区分。
    Visible: Boolean;                    // 描画対象に含める状態。
  end;

  TVectArtDocument = class
  private
    FLayers: TObjectList<TVectArtLayer>;
    FChangePending: Boolean;
    FDeferredChanged: Boolean;
    FDeferredNotificationCount: Integer;
    FInteractiveChanged: Boolean;
    FInteractiveUpdateCount: Integer;
    FOnChanged: TNotifyEvent;
    FRevision: Int64;
    FSelectedIndex: Integer;
    FSelectedLayers: TList<Integer>;
    FUpdateCount: Integer;
    function GetCanvasLayer: TVectArtCanvasLayer;
    function GetLayer(Index: Integer): TVectArtLayer;
    function GetLayerCount: Integer;
    function GetIsInteractiveUpdate: Boolean;
    function GetSelectionCount: Integer;
    procedure SelectionChanged;
    procedure SetSelectedLayersCore(const Indices: array of Integer;
      Notify: Boolean);
    procedure SetSelectedIndex(const Value: Integer);
  public
    constructor Create;
    destructor Destroy; override;
    procedure BeginInteractiveUpdate;
    // 高頻度操作中の変更通知だけをまとめ、RevisionとDocument内容は即時更新する。
    procedure BeginDeferredNotification;
    procedure BeginUpdate;
    procedure Changed;
    procedure EndInteractiveUpdate;
    // 対応する開始以降に変更があれば、最後にOnChangedを1回だけ呼ぶ。
    procedure EndDeferredNotification;
    procedure EndUpdate;
    function GetSelectedLayerIndices: TArray<Integer>;
    // 所有権を呼び出し側へ移し、レイヤーデータを破棄せずDocumentから取り外す。
    function ExtractLayer(Index: Integer): TVectArtLayer;
    // 呼び出し側から所有権を受け取り、既存レイヤーを指定積層位置へ挿入する。
    function InsertLayer(Index: Integer; Layer: TVectArtLayer): Integer;
    function InsertRectangle(Index: Integer;
      const Data: TVectArtRectangleData): Integer;
    // 角丸半径と回転を含む角丸四角を指定位置へ挿入し、実際のレイヤー番号を返す。
    function InsertRoundedRectangle(Index: Integer;
      const Data: TScreenLayoutRoundedRectangleData): Integer;
    // 塗りと回転を持つ楕円を指定位置へ挿入し、実際のレイヤー番号を返す。
    function InsertEllipse(Index: Integer;
      const Data: TScreenLayoutEllipseData): Integer;
    function InsertRectangleLine(Index: Integer;
      const Data: TScreenLayoutRectangleLineData): Integer;
    function InsertRoundedRectangleLine(Index: Integer;
      const Data: TScreenLayoutRoundedRectangleLineData): Integer;
    function InsertEllipseLine(Index: Integer;
      const Data: TScreenLayoutEllipseLineData): Integer;
    // 基礎楕円と角度、線属性を持つ円弧を指定位置へ挿入する。
    function InsertArc(Index: Integer;
      const Data: TScreenLayoutArcData): Integer;
    function InsertEllipseArcShape(Index: Integer;
      const Data: TScreenLayoutEllipseArcShapeData): Integer;
    function InsertPath(Index: Integer; const Data: TVectArtPathData): Integer;
    // 複数の閉輪郭を持つShapeを指定位置へ挿入し、実際のレイヤー番号を返す。
    function InsertShape(Index: Integer;
      const Data: TScreenLayoutShapeData): Integer;
    function InsertImage(Index: Integer; const Data: TVectArtImageData): Integer;
    function InsertText(Index: Integer; const Data: TScreenLayoutTextData): Integer;
    function IsLayerSelected(Index: Integer): Boolean;
    procedure SetCanvasSize(AWidth, AHeight: Integer);
    procedure SetRectangleBounds(Index: Integer; const Value: TRectF);
    procedure SetRectangleFillColor(Index: Integer; Value: TColor);
    procedure SetRectangleRotation(Index: Integer; Value: Single);
    procedure SetRectangleLineBounds(Index: Integer; const Value: TRectF);
    procedure SetRectangleLineRotation(Index: Integer; Value: Single);
    procedure SetRectangleLineStroke(Index: Integer; Color: TColor;
      Width: Single; Style: TVectArtMifStrokeStyle);
    procedure SetRoundedRectangleLineCornerRadii(Index: Integer;
      const Value: TScreenLayoutCornerRadii);
    procedure SetArcBounds(Index: Integer; const Value: TRectF);
    procedure SetArcAngles(Index: Integer; StartAngleDegrees,
      SweepAngleDegrees: Single);
    procedure SetArcLineCap(Index: Integer; Value: TVectArtLineCap);
    procedure SetArcRotation(Index: Integer; Value: Single);
    procedure SetArcStroke(Index: Integer; Color: TColor; Width: Single;
      Style: TVectArtMifStrokeStyle);
    procedure SetEllipseArcShapeAngles(Index: Integer; StartAngleDegrees,
      SweepAngleDegrees: Single);
    // 角丸四角の各隅半径を辺内へ収まる値に制限して更新する。
    procedure SetRoundedRectangleCornerRadii(Index: Integer;
      const Value: TScreenLayoutCornerRadii);
    procedure SetImagePoints(Index: Integer;
      const Points: TVectArtImagePoints);
    procedure SetTextData(Index: Integer; const Data: TScreenLayoutTextData);
    // Document内またはグループ内の既存文字へ全永続属性を適用し、変更を通知する。
    procedure SetTextLayerData(Layer: TScreenLayoutTextLayer;
      const Data: TScreenLayoutTextData);
    procedure SetPathLineCap(Index: Integer; Value: TVectArtLineCap);
    procedure SetLayerLocked(Index: Integer; Value: Boolean);
    procedure SetLayerOpacity(Index: Integer; Value: Single);
    procedure SetLayerVisible(Index: Integer; Value: Boolean);
    procedure MoveLayer(FromIndex, ToIndex: Integer);
    function RemoveRectangle(Index: Integer;
      out Data: TVectArtRectangleData): Boolean;
    // 角丸四角を削除し、Undoで型と全属性を復元できるデータを返す。
    function RemoveRoundedRectangle(Index: Integer;
      out Data: TScreenLayoutRoundedRectangleData): Boolean;
    function RemoveEllipse(Index: Integer;
      out Data: TScreenLayoutEllipseData): Boolean;
    function RemoveRectangleLine(Index: Integer;
      out Data: TScreenLayoutRectangleLineData): Boolean;
    function RemoveRoundedRectangleLine(Index: Integer;
      out Data: TScreenLayoutRoundedRectangleLineData): Boolean;
    function RemoveEllipseLine(Index: Integer;
      out Data: TScreenLayoutEllipseLineData): Boolean;
    function RemoveArc(Index: Integer; out Data: TScreenLayoutArcData): Boolean;
    function RemoveEllipseArcShape(Index: Integer;
      out Data: TScreenLayoutEllipseArcShapeData): Boolean;
    function RemovePath(Index: Integer; out Data: TVectArtPathData): Boolean;
    // Shapeを削除し、Undo用の独立したデータをDataへ返す。
    function RemoveShape(Index: Integer;
      out Data: TScreenLayoutShapeData): Boolean;
    function RemoveImage(Index: Integer; out Data: TVectArtImageData): Boolean;
    function RemoveText(Index: Integer; out Data: TScreenLayoutTextData): Boolean;
    // Pathのアンカー、制御点、区間種別を深いコピーで置換する。
    procedure SetPathVertices(Index: Integer;
      const Vertices: TArray<TScreenLayoutVertex>);
    procedure SetPathWidthPoints(Index: Integer;
      const WidthPoints: TArray<TScreenLayoutStrokeWidthPoint>);
    procedure SetPathStroke(Index: Integer; Color: TColor; Width: Single;
      Style: TVectArtMifStrokeStyle);
    // Shapeの輪郭群を深いコピーで置換し、Document変更を通知する。
    procedure SetShapeContours(Index: Integer;
      const Contours: TArray<TScreenLayoutContour>);
    // Shapeの塗り色と複数輪郭の内外判定規則を更新する。
    procedure SetShapeFill(Index: Integer; Color: TColor;
      FillRule: TScreenLayoutFillRule);
    // Shapeの全輪郭へ共通適用する縁取り設定を更新する。
    procedure SetShapeStroke(Index: Integer; Color: TColor; Width: Single;
      Style: TVectArtMifStrokeStyle);
    procedure SelectLayerRange(AnchorIndex, TargetIndex: Integer;
      Additive: Boolean);
    procedure SetSelectedLayers(const Indices: array of Integer);
    procedure ToggleSelectedLayer(Index: Integer);
    property CanvasLayer: TVectArtCanvasLayer read GetCanvasLayer;
    property LayerCount: Integer read GetLayerCount;
    property Layers[Index: Integer]: TVectArtLayer read GetLayer; default;
    property IsInteractiveUpdate: Boolean read GetIsInteractiveUpdate;
    property OnChanged: TNotifyEvent read FOnChanged write FOnChanged;
    property Revision: Int64 read FRevision;
    property SelectedIndex: Integer read FSelectedIndex write SetSelectedIndex;
    property SelectionCount: Integer read GetSelectionCount;
  end;

const
  DEFAULT_CANVAS_WIDTH = 1920;
  DEFAULT_CANVAS_HEIGHT = 1080;
  // 旧実装名はMIF style 3（ダッシュ・ドット）として互換維持する。
  vssDashed: TVectArtMifStrokeStyle = vssDashDot;

function VectArtStrokeDashIntervals(Style: TVectArtMifStrokeStyle;
  Width: Single): TArray<Single>;
function VectArtStrokeUsesRoundCaps(Style: TVectArtMifStrokeStyle): Boolean;
// 見た目を変えずにPathを可変幅へ切り替える両端100%の幅点を返す。
function UniformScreenLayoutStrokeWidthPoints:
  TArray<TScreenLayoutStrokeWidthPoint>;
// 文字パスへ渡す文字列を改行を含まない単一行へ正規化する。
function NormalizeScreenLayoutTextPathText(const Value: string): string;
// 4隅へ同じ半径を設定した角丸値を返す。
function UniformScreenLayoutCornerRadii(Radius: Single): TScreenLayoutCornerRadii;
// 各辺で隣接半径が重ならない比率へ角丸値を縮小する。
function ClampScreenLayoutCornerRadii(const Bounds: TRectF;
  const Value: TScreenLayoutCornerRadii): TScreenLayoutCornerRadii;

implementation

uses
  System.Math, ScreenLayoutEllipseGeometry, ScreenLayoutGeometry;

{ TScreenLayoutGroupLayer }

{$I ScreenLayoutDocumentLayerTypes.inc}

constructor TVectArtDocument.Create;
begin
  inherited Create;
  FLayers := TObjectList<TVectArtLayer>.Create(True);
  FSelectedLayers := TList<Integer>.Create;
  FLayers.Add(TVectArtCanvasLayer.Create(DEFAULT_CANVAS_WIDTH,
    DEFAULT_CANVAS_HEIGHT, clWhite));
  FSelectedIndex := -1;
end;

destructor TVectArtDocument.Destroy;
begin
  FSelectedLayers.Free;
  FLayers.Free;
  inherited Destroy;
end;

procedure TVectArtDocument.Changed;
begin
  if FUpdateCount > 0 then
  begin
    FChangePending := True;
    Exit;
  end;
  Inc(FRevision);
  if FDeferredNotificationCount > 0 then
  begin
    FDeferredChanged := True;
    Exit;
  end;
  if FInteractiveUpdateCount > 0 then
    FInteractiveChanged := True;
  if Assigned(FOnChanged) then
    FOnChanged(Self);
end;

procedure TVectArtDocument.BeginDeferredNotification;
begin
  Inc(FDeferredNotificationCount);
end;

procedure TVectArtDocument.BeginInteractiveUpdate;
begin
  Inc(FInteractiveUpdateCount);
end;

procedure TVectArtDocument.BeginUpdate;
begin
  Inc(FUpdateCount);
end;

procedure TVectArtDocument.EndInteractiveUpdate;
begin
  if FInteractiveUpdateCount <= 0 then
    Exit;
  Dec(FInteractiveUpdateCount);
  if (FInteractiveUpdateCount = 0) and FInteractiveChanged then
  begin
    FInteractiveChanged := False;
    if Assigned(FOnChanged) then
      FOnChanged(Self);
  end;
end;

procedure TVectArtDocument.EndDeferredNotification;
begin
  if FDeferredNotificationCount <= 0 then
    Exit;
  Dec(FDeferredNotificationCount);
  if (FDeferredNotificationCount = 0) and FDeferredChanged then
  begin
    FDeferredChanged := False;
    if Assigned(FOnChanged) then
      FOnChanged(Self);
  end;
end;

procedure TVectArtDocument.EndUpdate;
begin
  if FUpdateCount <= 0 then
    Exit;
  Dec(FUpdateCount);
  if (FUpdateCount = 0) and FChangePending then
  begin
    FChangePending := False;
    Changed;
  end;
end;

procedure TVectArtDocument.SelectionChanged;
begin
  if FDeferredNotificationCount > 0 then
  begin
    FDeferredChanged := True;
    Exit;
  end;
  if Assigned(FOnChanged) then
    FOnChanged(Self);
end;

function TVectArtDocument.GetSelectedLayerIndices: TArray<Integer>;
begin
  Result := FSelectedLayers.ToArray;
end;

function TVectArtDocument.ExtractLayer(Index: Integer): TVectArtLayer;
var
  I: Integer;
  Selection: TList<Integer>;
begin
  if (Index <= 0) or (Index >= FLayers.Count) then
    raise EArgumentOutOfRangeException.Create('Index');
  Result := FLayers.Extract(FLayers[Index]);
  Selection := TList<Integer>.Create;
  try
    for I := 0 to FSelectedLayers.Count - 1 do
      if FSelectedLayers[I] < Index then
        Selection.Add(FSelectedLayers[I])
      else if FSelectedLayers[I] > Index then
        Selection.Add(FSelectedLayers[I] - 1);
    SetSelectedLayersCore(Selection.ToArray, False);
  finally
    Selection.Free;
  end;
  Changed;
end;

function TVectArtDocument.InsertLayer(Index: Integer;
  Layer: TVectArtLayer): Integer;
var
  I: Integer;
  Selection: TArray<Integer>;
begin
  if Layer = nil then
    raise EArgumentNilException.Create('Layer');
  Result := EnsureRange(Index, 1, FLayers.Count);
  Selection := FSelectedLayers.ToArray;
  FLayers.Insert(Result, Layer);
  for I := 0 to High(Selection) do
    if Selection[I] >= Result then
      Inc(Selection[I]);
  SetSelectedLayersCore(Selection, False);
  Changed;
end;

function TVectArtDocument.GetIsInteractiveUpdate: Boolean;
begin
  Result := FInteractiveUpdateCount > 0;
end;

{$I ScreenLayoutDocumentLayerChanges.inc}

function TVectArtDocument.GetCanvasLayer: TVectArtCanvasLayer;
begin
  if (FLayers.Count > 0) and (FLayers[0] is TVectArtCanvasLayer) then
    Result := TVectArtCanvasLayer(FLayers[0])
  else
    Result := nil;
end;

function TVectArtDocument.GetLayer(Index: Integer): TVectArtLayer;
begin
  Result := FLayers[Index];
end;

function TVectArtDocument.GetLayerCount: Integer;
begin
  Result := FLayers.Count;
end;

function TVectArtDocument.GetSelectionCount: Integer;
begin
  Result := FSelectedLayers.Count;
end;

function TVectArtDocument.IsLayerSelected(Index: Integer): Boolean;
begin
  Result := FSelectedLayers.Contains(Index);
end;

procedure TVectArtDocument.SetCanvasSize(AWidth, AHeight: Integer);
var
  Canvas: TVectArtCanvasLayer;
begin
  Canvas := GetCanvasLayer;
  if Canvas = nil then
    Exit;
  AWidth := Max(AWidth, 1);
  AHeight := Max(AHeight, 1);
  if (Canvas.Width = AWidth) and (Canvas.Height = AHeight) then
    Exit;
  Canvas.Width := AWidth;
  Canvas.Height := AHeight;
  Changed;
end;

procedure TVectArtDocument.SetSelectedIndex(const Value: Integer);
var
  NewValue: Integer;
begin
  NewValue := EnsureRange(Value, -1, FLayers.Count - 1);
  if (FSelectedIndex = NewValue) and
    (((NewValue < 0) and (FSelectedLayers.Count = 0)) or
     ((FSelectedLayers.Count = 1) and (FSelectedLayers[0] = NewValue))) then
    Exit;
  FSelectedLayers.Clear;
  if NewValue >= 0 then
    FSelectedLayers.Add(NewValue);
  FSelectedIndex := NewValue;
  SelectionChanged;
end;

procedure TVectArtDocument.SetSelectedLayers(const Indices: array of Integer);
begin
  SetSelectedLayersCore(Indices, True);
end;

procedure TVectArtDocument.SelectLayerRange(AnchorIndex,
  TargetIndex: Integer; Additive: Boolean);
var
  FirstIndex: Integer;
  I: Integer;
  LastIndex: Integer;
  Selection: TList<Integer>;
begin
  if FLayers.Count <= 1 then
    Exit;
  AnchorIndex := EnsureRange(AnchorIndex, 1, FLayers.Count - 1);
  TargetIndex := EnsureRange(TargetIndex, 1, FLayers.Count - 1);
  FirstIndex := Min(AnchorIndex, TargetIndex);
  LastIndex := Max(AnchorIndex, TargetIndex);
  Selection := TList<Integer>.Create;
  try
    if Additive then
      Selection.AddRange(FSelectedLayers);
    for I := FirstIndex to LastIndex do
      if not Selection.Contains(I) then
        Selection.Add(I);
    Selection.Sort;
    // レイヤー操作用の昇順選択を保ちつつ、最後に指した範囲端をアクティブにする。
    SetSelectedLayersCore(Selection.ToArray, False);
    FSelectedIndex := TargetIndex;
    SelectionChanged;
  finally
    Selection.Free;
  end;
end;

procedure TVectArtDocument.SetSelectedLayersCore(
  const Indices: array of Integer; Notify: Boolean);
var
  I: Integer;
  Index: Integer;
  HasSelectionChanged: Boolean;
  ValidIndices: TList<Integer>;
begin
  ValidIndices := TList<Integer>.Create;
  try
    for Index in Indices do
      if (Index > 0) and (Index < FLayers.Count) and
        not ValidIndices.Contains(Index) then
        ValidIndices.Add(Index);
    HasSelectionChanged := ValidIndices.Count <> FSelectedLayers.Count;
    if not HasSelectionChanged then
      for I := 0 to ValidIndices.Count - 1 do
        if ValidIndices[I] <> FSelectedLayers[I] then
        begin
          HasSelectionChanged := True;
          Break;
        end;
    if not HasSelectionChanged then
      Exit;
    FSelectedLayers.Clear;
    FSelectedLayers.AddRange(ValidIndices);
    if FSelectedLayers.Count > 0 then
      FSelectedIndex := FSelectedLayers[FSelectedLayers.Count - 1]
    else
      FSelectedIndex := -1;
  finally
    ValidIndices.Free;
  end;
  if Notify then
    SelectionChanged;
end;

procedure TVectArtDocument.ToggleSelectedLayer(Index: Integer);
var
  Added: Boolean;
  Selection: TList<Integer>;
begin
  if (Index <= 0) or (Index >= FLayers.Count) then
    Exit;
  Selection := TList<Integer>.Create;
  try
    Selection.AddRange(FSelectedLayers);
    Added := not Selection.Contains(Index);
    if not Added then
      Selection.Remove(Index)
    else
      Selection.Add(Index);
    Selection.Sort;
    // 選択配列は積層順のまま保ち、Ctrlクリックした対象だけをアクティブとして別管理する。
    SetSelectedLayersCore(Selection.ToArray, False);
    if Added then
      FSelectedIndex := Index
    else if Selection.Count > 0 then
      FSelectedIndex := Selection[Selection.Count - 1]
    else
      FSelectedIndex := -1;
    SelectionChanged;
  finally
    Selection.Free;
  end;
end;

{$I ScreenLayoutDocumentLayerProperties.inc}

procedure TVectArtDocument.SetLayerLocked(Index: Integer; Value: Boolean);
begin
  if (Index < 0) or (Index >= FLayers.Count) or
    (FLayers[Index].Locked = Value) then
    Exit;
  FLayers[Index].Locked := Value;
  Changed;
end;

procedure TVectArtDocument.SetLayerOpacity(Index: Integer; Value: Single);
var
  NewValue: Single;
begin
  if (Index < 0) or (Index >= FLayers.Count) then
    Exit;
  NewValue := EnsureRange(Value, 0.0, 1.0);
  if SameValue(FLayers[Index].Opacity, NewValue) then
    Exit;
  FLayers[Index].Opacity := NewValue;
  Changed;
end;

procedure TVectArtDocument.SetLayerVisible(Index: Integer; Value: Boolean);
begin
  if (Index < 0) or (Index >= FLayers.Count) or
    (FLayers[Index].Visible = Value) then
    Exit;
  FLayers[Index].Visible := Value;
  Changed;
end;

end.

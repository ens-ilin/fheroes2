# Export text outlines only. The game uses a prebuilt local UI layer.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
function Get-LetterOutline([string]$text,[string]$family) {
    $font=[Drawing.FontFamily]::new($family)
    $shape=[Drawing.Drawing2D.GraphicsPath]::new()
    try {
        $shape.AddString($text,$font,[int][Drawing.FontStyle]::Bold,108,[Drawing.PointF]::new(0,0),[Drawing.StringFormat]::GenericTypographic)
        $shape.Flatten($null,0.22)
        $pts=$shape.PathPoints
        $kind=$shape.PathTypes
        $segments=[Collections.Generic.List[object]]::new()
        for($i=0;$i -lt $pts.Count;$i++){
            $segments.Add(@([Math]::Round($pts[$i].X,2),[Math]::Round($pts[$i].Y,2),[int]($kind[$i] -band 7)))
        }
        return $segments.ToArray()
    } finally { $shape.Dispose(); $font.Dispose() }
}
$paths=@{
  name=Get-LetterOutline 'ЕРОИ' 'Georgia'
  line=Get-LetterOutline 'Меча и Магии' 'Georgia'
  game=Get-LetterOutline 'Война за престол' 'Georgia'
}
$paths | ConvertTo-Json -Depth 6 -Compress | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'outlines.json') -Encoding ascii

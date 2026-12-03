# Generates src\ui\resources\calcul.ico: a miniature of the calculator window
# (rounded tile, display strip, 3x3 keypad and an accent operator column).
# Run: powershell -ExecutionPolicy Bypass -File tools\make_icon.ps1

Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $root "src\ui\resources"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$outFile = Join-Path $outDir "calcul.ico"

function New-Color([string]$hex, [int]$alpha = 255) {
    $c = [System.Drawing.ColorTranslator]::FromHtml($hex)
    return [System.Drawing.Color]::FromArgb($alpha, $c.R, $c.G, $c.B)
}

function Add-RoundRect($path, [single]$x, [single]$y, [single]$w, [single]$h, [single]$r) {
    $d = 2 * $r
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
}

function Draw-Icon([int]$size) {
    $bmp = New-Object System.Drawing.Bitmap $size, $size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.Clear([System.Drawing.Color]::Transparent)

    $s = [single]$size
    # Tile
    $tile = New-Object System.Drawing.Drawing2D.GraphicsPath
    Add-RoundRect $tile (0.02 * $s) (0.02 * $s) (0.96 * $s) (0.96 * $s) (0.20 * $s)
    $g.FillPath((New-Object System.Drawing.SolidBrush (New-Color '#202020')), $tile)

    # Display strip
    $disp = New-Object System.Drawing.Drawing2D.GraphicsPath
    Add-RoundRect $disp (0.12 * $s) (0.12 * $s) (0.76 * $s) (0.26 * $s) (0.05 * $s)
    $g.FillPath((New-Object System.Drawing.SolidBrush (New-Color '#2D2D2D')), $disp)

    # Caret on the display
    if ($size -ge 32) {
        $caretW = [Math]::Max(1.0, 0.012 * $s)
        $g.FillRectangle((New-Object System.Drawing.SolidBrush (New-Color '#0067C0')), (0.82 * $s), (0.16 * $s), $caretW, (0.18 * $s))
    }

    # Result digits (only where legible)
    if ($size -ge 48) {
        $fontSize = [single](0.14 * $s)
        $font = New-Object System.Drawing.Font 'Segoe UI', $fontSize, ([System.Drawing.FontStyle]::Regular), ([System.Drawing.GraphicsUnit]::Pixel)
        $fmt = New-Object System.Drawing.StringFormat
        $fmt.Alignment = [System.Drawing.StringAlignment]::Far
        $fmt.LineAlignment = [System.Drawing.StringAlignment]::Center
        $g.DrawString('145', $font, (New-Object System.Drawing.SolidBrush (New-Color '#FFFFFF')), (New-Object System.Drawing.RectangleF (0.12 * $s), (0.12 * $s), (0.68 * $s), (0.26 * $s)), $fmt)
        $font.Dispose()
    }

    # Keypad: 3x3 digit keys and an accent operator column
    $grey = New-Brush-Grey
    $accent = New-Object System.Drawing.SolidBrush (New-Color '#0067C0')
    $r = 0.072 * $s
    $cols = @(0.27, 0.46, 0.65)
    $rows = @(0.52, 0.69, 0.86)
    foreach ($y in $rows) {
        foreach ($x in $cols) {
            $g.FillEllipse($grey, ($x * $s - $r), ($y * $s - $r), (2 * $r), (2 * $r))
        }
        $g.FillEllipse($accent, (0.84 * $s - $r), ($y * $s - $r), (2 * $r), (2 * $r))
    }

    $g.Dispose()
    return $bmp
}

function New-Brush-Grey {
    return New-Object System.Drawing.SolidBrush (New-Color '#4A4A4A')
}

# Sizes stored in the .ico (256 is written as width/height byte 0)
$sizes = 16, 24, 32, 48, 64, 256
$pngs = @()
foreach ($size in $sizes) {
    $bmp = Draw-Icon $size
    $ms = New-Object System.IO.MemoryStream
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngs += , ($ms.ToArray())
    $bmp.Dispose()
}

$stream = New-Object System.IO.MemoryStream
$writer = New-Object System.IO.BinaryWriter $stream
$writer.Write([uint16]0)                 # reserved
$writer.Write([uint16]1)                 # type: icon
$writer.Write([uint16]$sizes.Count)      # image count
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $dim = if ($sizes[$i] -ge 256) { 0 } else { $sizes[$i] }
    $writer.Write([byte]$dim)            # width
    $writer.Write([byte]$dim)            # height
    $writer.Write([byte]0)               # palette
    $writer.Write([byte]0)               # reserved
    $writer.Write([uint16]1)             # colour planes
    $writer.Write([uint16]32)            # bits per pixel
    $writer.Write([uint32]$pngs[$i].Length)
    $writer.Write([uint32]$offset)
    $offset += $pngs[$i].Length
}
foreach ($png in $pngs) { $writer.Write($png) }
$writer.Flush()
[System.IO.File]::WriteAllBytes($outFile, $stream.ToArray())
$writer.Dispose()
Write-Output "Wrote $outFile ($($stream.Length) bytes)"

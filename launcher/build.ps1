$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$compiler = 'C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe'
$outputDirectory = Join-Path $projectRoot 'bin'
$outputFile = Join-Path $outputDirectory 'MuZeus Launcher.exe'
$sourceFile = Join-Path $projectRoot 'Launcher.cs'
$backgroundFile = Join-Path $projectRoot 'assets\launcher-background-v2.jpg'
$logoFile = Join-Path $projectRoot 'assets\muzeus-icon.png'
$iconFile = Join-Path $projectRoot 'assets\MuZeus.ico'

if (-not (Test-Path -LiteralPath $compiler)) {
    throw "Compilador .NET Framework nao encontrado: $compiler"
}

New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null

$arguments = @(
    '/nologo',
    '/target:winexe',
    '/platform:x86',
    '/optimize+',
    ('/win32icon:' + $iconFile),
    ('/resource:' + $backgroundFile + ',MuZeus.Launcher.Background.png'),
    ('/resource:' + $logoFile + ',MuZeus.Launcher.Logo.png'),
    '/reference:System.dll',
    '/reference:System.Drawing.dll',
    '/reference:System.Security.dll',
    '/reference:System.Web.Extensions.dll',
    '/reference:System.Windows.Forms.dll',
    ('/out:' + $outputFile),
    $sourceFile,
    (Join-Path $projectRoot 'LauncherFileCache.cs')
)

& $compiler $arguments
if ($LASTEXITCODE -ne 0) {
    throw "Falha ao compilar o launcher. Codigo: $LASTEXITCODE"
}

Copy-Item -LiteralPath (Join-Path $projectRoot 'Launcher.ini') -Destination $outputDirectory -Force
Write-Output "Launcher compilado: $outputFile"

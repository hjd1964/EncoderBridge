param([Parameter(Mandatory = $true)][string]$OutputDirectory)

$repoRoot = Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$header = Get-Content -LiteralPath (Join-Path $repoRoot 'src/lib/encoder/bissc/Bissc.h') -Raw
$source = Get-Content -LiteralPath (Join-Path $repoRoot 'src/lib/encoder/bissc/Bissc.cpp') -Raw
if (!$header.Contains('#include "../EncoderBase.h"') -or
    !$source.Contains('#include "Bissc.h"') -or
    !$source.Contains('#include "../../gpioEx/GpioEx.h"')) {
  throw 'BiSS-C include layout changed; update the host-test include substitutions.'
}
$header = $header.Replace('#include "../EncoderBase.h"', '#include "BisscTestSupport.h"')
$source = $source.Replace('#include "Bissc.h"', '#include "Bissc.host.h"')
$source = $source.Replace('#include "../../gpioEx/GpioEx.h"', '')
Set-Content -LiteralPath (Join-Path $OutputDirectory 'Bissc.host.h') -Value $header
Set-Content -LiteralPath (Join-Path $OutputDirectory 'Bissc.host.cpp') -Value $source

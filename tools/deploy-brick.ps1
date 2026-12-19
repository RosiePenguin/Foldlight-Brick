[CmdletBinding(DefaultParameterSetName='SSH')]
param(
    [Parameter(Mandatory, Position=0, ParameterSetName='SSH')]
    [ValidatePattern('^([a-zA-Z0-9_][a-zA-Z0-9_-]*@)?[a-zA-Z0-9][a-zA-Z0-9.-]*$')]
    [string]$Device,
    [Parameter(Mandatory, ParameterSetName='USB')]
    [switch]$Usb,
    [ValidateSet('UDISK','SDCARD')]
    [string]$Storage = 'UDISK'
)
$ErrorActionPreference = 'Stop'
$target = "/mnt/$Storage/Apps/Foldlight"
$package = Join-Path (Split-Path -Parent $PSScriptRoot) 'dist\Brick\Apps\Foldlight'
foreach ($item in 'foldlight','launch.sh','config.json','icon.png','levels/index.txt','assets/beacon.obj') {
    if (!(Test-Path -LiteralPath (Join-Path $package $item) -PathType Leaf)) {
        throw "Missing $item in $package. Run tools\build.ps1 -Target Brick first."
    }
}
$installerPath = Join-Path $PSScriptRoot 'install-brick.sh'
$installer = [IO.File]::ReadAllText($installerPath).Replace([string][char]13, '')
function Install-FoldlightUsb([string]$ArchivePath) {
    $adb = Get-Command adb.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (!$adb) {
        throw 'Install Android SDK Platform-Tools and add its platform-tools folder to PATH. See docs/BRICK.md.'
    }
    $state = & $adb.Source -d get-state
    if ($LASTEXITCODE -ne 0 -or "$state".Trim() -cne 'device') {
        throw 'Check adb devices. Only one authorized USB device in state device is supported.'
    }
    $serial = & $adb.Source -d get-serialno
    if ($LASTEXITCODE -ne 0 -or !$serial -or $serial -eq 'unknown') {
        throw 'Connect exactly one USB device. Check adb devices for an authorized device.'
    }
    $machine = & $adb.Source -s $serial shell 'test -d /usr/trimui && uname -m'
    if ($LASTEXITCODE -ne 0 -or "$machine".Trim() -ne 'aarch64') {
        throw 'Expected an authorized ARM64 TrimUI over USB. Nothing uploaded.'
    }
    $tempDir = & $adb.Source -s $serial shell 'mktemp -d /tmp/foldlight.XXXXXX'
    if ($LASTEXITCODE -ne 0 -or "$tempDir".Trim() -cnotmatch '^/tmp/foldlight\.[a-zA-Z0-9]{6}$') {
        throw 'Cannot create a temporary directory on the Brick.'
    }
    $tempDir = "$tempDir".Trim()
    try {
        & $adb.Source -s $serial push $ArchivePath "$tempDir/app.tar"
        if ($LASTEXITCODE -ne 0) { throw 'USB package upload failed.' }
        & $adb.Source -s $serial push $installerPath "$tempDir/install.sh"
        if ($LASTEXITCODE -ne 0) { throw 'USB installer upload failed.' }
        $result = & $adb.Source -s $serial shell "target=$target sh $tempDir/install.sh < $tempDir/app.tar"
        $status = $LASTEXITCODE
        $result | Write-Output
        if ($status -ne 0 -or "$result" -notlike "*Installed $target.*") {
            throw 'USB installation was not confirmed. Check the device output above.'
        }
    } finally {
        & $adb.Source -s $serial shell "rm -f $tempDir/app.tar $tempDir/install.sh && rmdir $tempDir"
    }
}
$ssh = $null
$archive = [IO.Path]::GetTempFileName()
try {
    tar.exe -cf $archive -C $package .
    if ($LASTEXITCODE -ne 0) { throw 'Could not pack Foldlight.' }
    if ($PSCmdlet.ParameterSetName -eq 'USB') {
        if (!$Usb) { throw 'Use -Usb to select USB deployment.' }
        Install-FoldlightUsb $archive
        return
    }
    $remote = "target='$target'" + [char]10 + $installer
    $ssh = New-Object System.Diagnostics.Process
    $ssh.StartInfo.FileName = (Get-Command ssh.exe -CommandType Application | Select-Object -First 1).Source
    $ssh.StartInfo.Arguments = '-T -o ConnectTimeout=10 ' + $Device + ' "' + $remote.Replace('"','\"') + '"'
    $ssh.StartInfo.UseShellExecute = $false
    $ssh.StartInfo.RedirectStandardInput = $true
    $stream = [IO.File]::OpenRead($archive)
    try {
        [void]$ssh.Start()
        $transferError = $null
        try {
            $stdin = $ssh.StandardInput.BaseStream
            $stream.CopyTo($stdin)
        } catch [System.IO.IOException] {
            $transferError = $_.Exception.GetBaseException().Message
        } finally {
            $stdin.Close()
            $ssh.WaitForExit()
        }
        if ($ssh.ExitCode -eq 255) {
            throw "SSH to $Device failed. Check the SSH message above. For a timeout, wake the Brick and confirm its Wi-Fi IP and SSH setting."
        }
        if ($ssh.ExitCode -ne 0) { throw "SSH deployment failed (exit $($ssh.ExitCode))." }
        if ($transferError) { throw "Incomplete transfer to $Device. $transferError" }
    } finally {
        $stream.Dispose()
    }
} finally {
    if ($ssh) { $ssh.Dispose() }
    Remove-Item -LiteralPath $archive -Force
}

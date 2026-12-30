# Read-only local preview. No Tauri access, network calls or saved state.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
$map = $view = $null
try {
    $map = [IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting(
        'Local\KuGouSmtcPlugin.Metadata.v2', [IO.MemoryMappedFiles.MemoryMappedFileRights]::Read)
    $view = $map.CreateViewStream(0, 2112, [IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)
    $data = [byte[]]::new(2112)
    for ($attempt = 0; $attempt -lt 4; $attempt++) {
        $view.Position = 1076
        if ($view.Read($data,0,4) -ne 4) { return }
        $seq = [BitConverter]::ToInt32($data,0)
        if ($seq -band 1) { continue }
        [Threading.Thread]::MemoryBarrier()
        $view.Position = 0
        if ($view.Read($data,0,2112) -ne 2112) { return }
        [Threading.Thread]::MemoryBarrier()
        $view.Position = 1076
        if ($view.Read($data,0,4) -ne 4 -or [BitConverter]::ToInt32($data,0) -ne $seq) { continue }
        if ([BitConverter]::ToUInt32($data,1084) -ne 1) { return }
        $age = ([long][Environment]::TickCount - [BitConverter]::ToUInt32($data,1080)) -band 4294967295L
        if ($age -gt 3000) { return }
        $time = [Text.Encoding]::Unicode.GetString($data,1034,40).Split([char]0)[0]
        if ($time -notmatch '^(?:[0-9]{2}:)?[0-5][0-9]:[0-5][0-9]/(?:[0-9]{2}:)?[0-5][0-9]:[0-5][0-9]$') { return }
        $label = [Text.Encoding]::Unicode.GetString($data,1088,1024).Split([char]0)[0].Trim() -replace '[\x00-\x1F]', ' '
        if (!$label) { return }
        $parts = $label -split ' - ',2
        if ($parts.Count -eq 2 -and $parts[1]) { $label = $parts[1] + ' - ' + $parts[0] }
        [Console]::WriteLine([char]::ConvertFromUtf32(0x1F4BF) + $label + ' [' + $time + ']')
        return
    }
} catch [IO.FileNotFoundException] {
    return
} finally {
    if ($view) { $view.Dispose() }
    if ($map) { $map.Dispose() }
}

param(
    [string]$ClientExe = '',
    [switch]$Restore
)
$ErrorActionPreference='Stop'
if(!$ClientExe){
    $candidates=@(Get-Process 'Clash for Windows' -ErrorAction SilentlyContinue|ForEach-Object {$_.Path}|Sort-Object -Unique)
    if($candidates.Count -ne 1){throw 'Start the intended Clash for Windows client, or provide -ClientExe with its full executable path.'}
    $ClientExe=$candidates[0]
}
$clientPath=(Resolve-Path -LiteralPath $ClientExe).Path
$resources=Join-Path (Split-Path -Parent $clientPath) 'resources'
$config=Join-Path $PSScriptRoot 'runtime/cfw-adapter.json'
$installer=Join-Path $PSScriptRoot 'install-cfw-adapter.py'
if(!(Test-Path -LiteralPath (Join-Path $resources 'app.asar'))){throw 'CFW app.asar was not found'}
if(!$Restore){
    & node (Join-Path $PSScriptRoot 'cfw-client-adapter.test.js')
    if($LASTEXITCODE -ne 0){throw 'Adapter self-test failed; client was not changed'}
    if(!(Test-Path -LiteralPath $config)){
        $random=[System.Security.Cryptography.RandomNumberGenerator]::Create()
        $pipeBytes=New-Object byte[] 16;$tokenBytes=New-Object byte[] 32
        $random.GetBytes($pipeBytes);$random.GetBytes($tokenBytes);$random.Dispose()
        $hex={param($bytes) -join ($bytes|ForEach-Object {$_.ToString('x2')})}
        $content=@{pipe='endfield-cfw-'+(& $hex $pipeBytes);token=(& $hex $tokenBytes)}|ConvertTo-Json
        [System.IO.File]::WriteAllText($config,$content,(New-Object System.Text.UTF8Encoding($false)))
    }
    $security=New-Object System.Security.AccessControl.FileSecurity
    $security.SetAccessRuleProtection($true,$false)
    $userSid=[System.Security.Principal.WindowsIdentity]::GetCurrent().User
    $security.AddAccessRule((New-Object System.Security.AccessControl.FileSystemAccessRule($userSid,'FullControl','Allow')))
    $systemSid=New-Object System.Security.Principal.SecurityIdentifier('S-1-5-18')
    $security.AddAccessRule((New-Object System.Security.AccessControl.FileSystemAccessRule($systemSid,'FullControl','Allow')))
    Set-Acl -LiteralPath $config -AclObject $security
}
$running=@(Get-Process 'Clash for Windows' -ErrorAction SilentlyContinue|Where-Object {$_.Path -eq $clientPath})
if($running.Count){
    Write-Host 'Closing CFW gracefully. Existing network connections may briefly reconnect.'
    Start-Process -FilePath $clientPath -ArgumentList 'clash://quit' -WindowStyle Hidden
    $deadline=[DateTime]::UtcNow.AddSeconds(25)
    do{
        Start-Sleep -Milliseconds 250
        $running=@(Get-Process 'Clash for Windows' -ErrorAction SilentlyContinue|Where-Object {$_.Path -eq $clientPath})
    }while($running.Count -and [DateTime]::UtcNow -lt $deadline)
    if($running.Count){throw 'CFW is still running. Exit it from its tray menu, then run this script again. No archive was changed.'}
}
$arguments=@($installer,'--resources',$resources,'--config',$config)
if($Restore){$arguments+='--restore'}
& python @arguments
if($LASTEXITCODE -ne 0){Start-Process -FilePath $clientPath -WindowStyle Hidden;throw 'Install/restore failed. The installer preserves the original ASAR.'}
Start-Process -FilePath $clientPath -WindowStyle Hidden
if($Restore){Write-Host 'Original CFW restored and restarted.';return}
$deadline=[DateTime]::UtcNow.AddSeconds(30)
do{
    Start-Sleep -Milliseconds 500
    & node -e "require(process.argv[1]).call('state',{},1500).then(s=>process.exit(s.connected?0:1),()=>process.exit(1))" (Join-Path $PSScriptRoot 'cfw-client.js')
    if($LASTEXITCODE -eq 0){Write-Host 'CFW client adapter connected. Your saved proxy, TUN and subscriptions were not edited.';return}
}while([DateTime]::UtcNow -lt $deadline)
throw 'CFW adapter did not become ready. Run this script with -Restore to restore the exact original client. User configuration remains intact.'

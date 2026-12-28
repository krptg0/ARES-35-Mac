# Wine: Get-CimInstance through Wine's WMI (COM), because the native MI API does not exist under Wine.
function Get-CimInstance {
    [CmdletBinding()] param([Parameter(Mandatory,Position=0)][string]$ClassName,[string]$Filter,[string]$Namespace='root\cimv2',[string[]]$Property,[uint32]$OperationTimeoutSec)
    try {
        $svc = (New-Object -ComObject WbemScripting.SWbemLocator).ConnectServer('.', $Namespace)
        $q = "SELECT * FROM $ClassName"; if ($Filter) { $q += " WHERE $Filter" }
        foreach ($i in $svc.ExecQuery($q)) {
            $h = [ordered]@{}
            # Wine does not enumerate the properties: read them by name
            $names = switch ($ClassName) {
                'Win32_Process' { 'Name','ProcessId','ParentProcessId','ExecutablePath','CommandLine' }
                'Win32_BaseBoard' { 'SerialNumber','Manufacturer','Product' }
                'Win32_VideoController' { 'Name','AdapterRAM','DriverVersion','DriverDate','PNPDeviceID' }
                'Win32_OperatingSystem' { 'Caption','Version','BuildNumber','LastBootUpTime','TotalVisibleMemorySize','FreePhysicalMemory' }
                default { $Property }
            }
            foreach ($n in $names) { $v = $null; try { $v = [System.__ComObject].InvokeMember($n, [Reflection.BindingFlags]::GetProperty, $null, $i, $null) } catch { }; $h[$n] = $v }
            if ($ClassName -eq 'Win32_Process' -and !$h['ExecutablePath']) {
                $x = $null; try { $x = (Get-Process -Id $h['ProcessId'] -ErrorAction Stop).Path } catch { }
                $h['ExecutablePath'] = $x
            }
            [pscustomobject]$h
        }
    } catch { Write-Error -Message ("CIM (Wine): " + $_.Exception.Message) }
}
Export-ModuleMember -Function Get-CimInstance

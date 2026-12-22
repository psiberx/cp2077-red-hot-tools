param ($ReleaseBin, $ProjectName = "RedHotTools")

$StageDir = "build/package"
$DistDir = "build/dist"
$Version = & $($PSScriptRoot + "\steps\get-version.ps1")

& $($PSScriptRoot + "\steps\compose-plugin-red4ext.ps1") -StageDir ${StageDir} -ProjectName ${ProjectName} -ReleaseBin ${ReleaseBin}
& $($PSScriptRoot + "\steps\compose-plugin-data.ps1") -StageDir ${StageDir} -ProjectName ${ProjectName}
& $($PSScriptRoot + "\steps\compose-cet-mod.ps1") -StageDir ${StageDir} -ProjectName ${ProjectName}
& $($PSScriptRoot + "\steps\create-zip-from-stage.ps1") -StageDir ${StageDir} -ProjectName ${ProjectName} -DistDir ${DistDir} -Version ${Version}

Remove-Item -Recurse ${StageDir}

#& $($PSScriptRoot + "\steps\compose-cet-mod.ps1") -StageDir ${StageDir} -ProjectName ${ProjectName}
#& $($PSScriptRoot + "\steps\create-zip-from-stage.ps1") -StageDir ${StageDir} -ProjectName ${ProjectName} -DistDir ${DistDir} -Version ${Version} -Suffix "-Overlay"
#
#Remove-Item -Recurse ${StageDir}

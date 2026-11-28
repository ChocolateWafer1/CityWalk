param([Parameter(Mandatory=$true)][string]$UProject)
# Merges the CityWalk C++ module, config and staged MetaHuman clothing into the created GASP project.
$ErrorActionPreference = 'Stop'
$projDir = Split-Path $UProject -Parent
$projName = [IO.Path]::GetFileNameWithoutExtension($UProject)
$src = 'C:\CityWalk\CityWalkSource'
$stage = 'C:\CityWalk\_staging\Content'

# 1. C++ module
New-Item -ItemType Directory -Force "$projDir\Source\CityWalk" | Out-Null
Copy-Item "$src\Source\CityWalk\*" "$projDir\Source\CityWalk\" -Recurse -Force

$target = @"
using UnrealBuildTool;
using System.Collections.Generic;

public class CityWalkTarget : TargetRules
{
	public CityWalkTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CityWalk");
	}
}
"@
$editorTarget = @"
using UnrealBuildTool;
using System.Collections.Generic;

public class CityWalkEditorTarget : TargetRules
{
	public CityWalkEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CityWalk");
	}
}
"@
Set-Content "$projDir\Source\CityWalk.Target.cs" $target -Encoding utf8
Set-Content "$projDir\Source\CityWalkEditor.Target.cs" $editorTarget -Encoding utf8

# 2. .uproject: add the module (keep everything else as Epic shipped it)
$json = Get-Content $UProject -Raw | ConvertFrom-Json
$mod = [pscustomobject]@{ Name = 'CityWalk'; Type = 'Runtime'; LoadingPhase = 'Default' }
if (-not $json.PSObject.Properties['Modules']) { $json | Add-Member -NotePropertyName Modules -NotePropertyValue @($mod) }
elseif (-not ($json.Modules | Where-Object Name -eq 'CityWalk')) { $json.Modules = @($json.Modules) + $mod }
$json | ConvertTo-Json -Depth 10 | Set-Content $UProject -Encoding utf8

# 3. Clothing packages (already laid out as /Game/Outfits/...)
# Move rather than copy to save ~7.5 GB of disk (the original .mhpkg files stay in _assets_raw as a backup).
robocopy $stage "$projDir\Content" /E /MOVE /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "robocopy failed with $LASTEXITCODE" }

"Integrated into $projDir (project name $projName)"


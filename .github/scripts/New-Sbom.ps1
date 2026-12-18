param(
    [Parameter(Mandatory)][string]$Payload,
    [Parameter(Mandatory)][string]$InstallerRoot,
    [Parameter(Mandatory)][string]$PackageDirectory,
    [Parameter(Mandatory)][string]$Revision
)

$ErrorActionPreference = 'Stop'
$portableRoot = (Resolve-Path $Payload).Path
$installedRoot = (Resolve-Path $InstallerRoot).Path
$archives = @(Get-ChildItem $PackageDirectory -File | Where-Object Extension -in '.exe', '.zip' |
    Sort-Object Name)
if ($archives.Count -ne 2 -or $archives[0].BaseName -ne $archives[1].BaseName -or
    $archives[0].BaseName -notmatch '^NEXVARY-Vault-(.+)-windows-x64$') {
    throw 'Expected a versioned installer and portable archive from the same build'
}
$version = $Matches[1]
$packageName = $archives[0].BaseName
$appSource = "https://github.com/nexvary/NEXVARY-Vault/archive/$Revision.tar.gz"

$files = [System.Collections.Generic.List[object]]::new()
$relationships = [System.Collections.Generic.List[object]]::new()
function Add-Relationship($From, $Type, $To) {
    $relationships.Add(@{spdxElementId = $From; relationshipType = $Type; relatedSpdxElement = $To})
}
function New-Component($Id, $Name, $Version, $Source, $License) {
    @{
        SPDXID = "SPDXRef-$Id"
        name = $Name
        versionInfo = $Version
        downloadLocation = $Source
        filesAnalyzed = $false
        licenseConcluded = 'NOASSERTION'
        licenseDeclared = $License
        copyrightText = 'NOASSERTION'
    }
}

$payloadId = 'SPDXRef-NEXVARY'
$application = New-Component NEXVARY 'NEXVARY Vault' $version $appSource 'GPL-3.0-only'
$application.filesAnalyzed = $true
$application.sourceInfo = "Revision $Revision. See SOURCE-REVISION.txt and THIRD-PARTY-NOTICES.md."
$packages = @(
    $application
    (New-Component KeePassXC 'KeePassXC core' '2.8.0' 'https://codeload.github.com/keepassxreboot/keepassxc/tar.gz/1c2f23ef5914c0f442a00533def1689857afb5a7' 'GPL-2.0-or-later')
    (New-Component Botan Botan '3.12.0' 'https://github.com/randombit/botan/archive/refs/tags/3.12.0.tar.gz' 'BSD-2-Clause')
    (New-Component QRencode libqrencode '4.1.1' 'https://github.com/fukuchi/libqrencode/archive/refs/tags/v4.1.1.tar.gz' 'LGPL-2.1-or-later')
    (New-Component Minizip minizip '1.3.2' 'https://github.com/madler/zlib/archive/refs/tags/v1.3.2.tar.gz' 'Zlib')
    (New-Component zlib zlib '1.3.2' 'https://github.com/madler/zlib/archive/refs/tags/v1.3.2.tar.gz' 'Zlib')
    (New-Component Qt 'Qt DLLs and plugins' '6.8.3' 'https://download.qt.io/archive/qt/6.8/6.8.3/single/qt-everywhere-src-6.8.3.tar.xz' 'LGPL-3.0-only')
)
foreach ($component in $packages | Where-Object SPDXID -in @('SPDXRef-KeePassXC', 'SPDXRef-Botan',
        'SPDXRef-QRencode', 'SPDXRef-Minizip', 'SPDXRef-zlib')) {
    Add-Relationship $payloadId STATIC_LINK $component.SPDXID
}
Add-Relationship $payloadId DYNAMIC_LINK SPDXRef-Qt

$runtimes = @(Get-ChildItem (Join-Path $portableRoot bin) -File | Where-Object Name -match '^(msvcp|vcruntime|concrt)')
if ($runtimes.Count -eq 0) { throw 'Missing Visual C++ runtime files' }
$runtimeVersion = ($runtimes.VersionInfo.FileVersion | Sort-Object -Unique) -join ', '
if (!$runtimeVersion) { throw 'Missing Visual C++ runtime version' }
$packages += New-Component MSVC 'Microsoft Visual C++ Redistributable' $runtimeVersion 'NOASSERTION' 'NOASSERTION'
Add-Relationship $payloadId DYNAMIC_LINK SPDXRef-MSVC

foreach ($archive in $archives) {
    $type = $archive.Extension.TrimStart('.')
    $package = New-Component "Windows-$type" $archive.Name $version 'NOASSERTION' 'NOASSERTION'
    $package.checksums = @(@{algorithm = 'SHA256'; checksumValue = (Get-FileHash $archive.FullName).Hash.ToLowerInvariant()})
    $packages += $package
    Add-Relationship SPDXRef-DOCUMENT DESCRIBES $package.SPDXID
    Add-Relationship $package.SPDXID CONTAINS $payloadId
}

foreach ($file in Get-ChildItem $portableRoot -File -Recurse | Sort-Object FullName) {
    $relative = [IO.Path]::GetRelativePath($portableRoot, $file.FullName).Replace('\', '/')
    $installed = Join-Path $installedRoot $relative
    $sha256 = (Get-FileHash $file.FullName).Hash.ToLowerInvariant()
    if (!(Test-Path -LiteralPath $installed -PathType Leaf) -or
        $sha256 -ne (Get-FileHash -LiteralPath $installed).Hash.ToLowerInvariant()) {
        throw "Installer and portable payloads differ for $relative"
    }
    $sha1 = (Get-FileHash $file.FullName -Algorithm SHA1).Hash.ToLowerInvariant()
    $fileId = "SPDXRef-File-$($files.Count + 1)"
    $files.Add(@{
        fileName = "./$relative"
        SPDXID = $fileId
        checksums = @(@{algorithm = 'SHA1'; checksumValue = $sha1},
                      @{algorithm = 'SHA256'; checksumValue = $sha256})
        licenseConcluded = 'NOASSERTION'
        licenseInfoInFiles = @('NOASSERTION')
        copyrightText = 'NOASSERTION'
    })
    Add-Relationship $payloadId CONTAINS $fileId
}
$extraFiles = @(Get-ChildItem $installedRoot -File -Recurse | Where-Object {
    $relative = [IO.Path]::GetRelativePath($installedRoot, $_.FullName)
    $relative -ne 'Uninstall.exe' -and !(Test-Path -LiteralPath (Join-Path $portableRoot $relative) -PathType Leaf)
})
if ($extraFiles.Count -ne 0) { throw 'Installer contains unexpected extra payload files' }

$hashes = @($files | ForEach-Object { $_.checksums[0].checksumValue })
[Array]::Sort($hashes, [StringComparer]::Ordinal)
$verification = [Security.Cryptography.SHA1]::HashData([Text.Encoding]::ASCII.GetBytes($hashes -join ''))
$application.packageVerificationCode = @{packageVerificationCodeValue = [Convert]::ToHexString($verification).ToLowerInvariant()}
$application.licenseInfoFromFiles = @('NOASSERTION')

@{
    spdxVersion = 'SPDX-2.3'
    dataLicense = 'CC0-1.0'
    SPDXID = 'SPDXRef-DOCUMENT'
    name = $packageName
    documentNamespace = "https://github.com/nexvary/NEXVARY-Vault/sbom/$Revision/$env:GITHUB_RUN_ID/$env:GITHUB_RUN_ATTEMPT"
    creationInfo = @{
        created = [DateTime]::UtcNow.ToString("yyyy-MM-dd'T'HH:mm:ss'Z'")
        creators = @('Organization: Nexvary Inc.')
    }
    packages = $packages
    files = $files.ToArray()
    relationships = $relationships.ToArray()
} | ConvertTo-Json -Depth 10 | Set-Content (Join-Path $PackageDirectory 'SBOM.spdx.json') -Encoding utf8

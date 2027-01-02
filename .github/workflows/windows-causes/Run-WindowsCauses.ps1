# What the eleven red Windows tests do, shown by running them one group at a time and keeping everything.
# One group per call: Debugger, A, C, D, E, F, Summary. A group records its results in causes-evidence/results.tsv
# and never stops another group: the workflow calls every group with if: always().
#
# Waiting is decided without a wall clock: looks every five seconds at the summed processor time of the test
# processes under the process this script started. Six looks with the same processes and the same summed
# processor time declare a wait; then every thread of every such process is read with cdb (~* kb) and only
# those own processes are ended, so the run finishes by itself.
param(
  [Parameter(Mandatory = $true)]
  [ValidateSet('Debugger', 'A', 'C', 'D', 'E', 'F', 'Summary')]
  [string]$Group
)

$ErrorActionPreference = 'Continue'
$Workspace = $env:GITHUB_WORKSPACE
if (-not $Workspace) { $Workspace = (Get-Location).Path }
$Build = Join-Path $Workspace 'build/windows-x64-dev'
$Evidence = Join-Path $Workspace 'causes-evidence'
$Results = Join-Path $Evidence 'results.tsv'
New-Item -ItemType Directory -Force $Evidence | Out-Null
$env:_NT_SYMBOL_PATH = $Build

function Write-Head([string]$Text) {
  Write-Output ''
  Write-Output "=== $Text ==="
  Write-Output "--- $Text"
}

function Add-Result([string]$Test, [string]$Verdict, [string]$Detail) {
  $clean = ($Detail -replace "[`t`r`n|]", ' ')
  if ($clean.Length -gt 300) { $clean = $clean.Substring(0, 300) }
  Add-Content -Path $Results -Value "$Test`t$Verdict`t$clean" -Encoding utf8
  Write-Output "RESULT $Test $Verdict $clean"
}

function Copy-LastTestLog([string]$Tag) {
  $src = Join-Path $Build 'Testing/Temporary/LastTest.log'
  if (Test-Path $src) {
    Copy-Item $src (Join-Path $Evidence "$Tag-LastTest.log") -Force
    Write-Output "kept whole LastTest.log as $Tag-LastTest.log ($((Get-Item $src).Length) bytes)"
  } else {
    Write-Output "no LastTest.log at $src"
  }
}

function Find-Cdb {
  $candidates = @(
    "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe",
    'C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe'
  )
  $cmd = Get-Command cdb.exe -ErrorAction SilentlyContinue
  if ($cmd) { $candidates += $cmd.Source }
  foreach ($candidate in $candidates) {
    if ($candidate -and (Test-Path $candidate)) { return $candidate }
  }
  return $null
}
$script:Cdb = Find-Cdb

function Get-Descendants([int]$RootId) {
  $all = Get-CimInstance Win32_Process -ErrorAction SilentlyContinue
  if (-not $all) { return @() }
  $children = @{}
  foreach ($proc in $all) {
    $key = [int]$proc.ParentProcessId
    if (-not $children.ContainsKey($key)) { $children[$key] = @() }
    $children[$key] += $proc
  }
  $found = @()
  $queue = @($RootId)
  while ($queue.Count -gt 0) {
    $parent = $queue[0]
    $queue = @($queue | Select-Object -Skip 1)
    if ($children.ContainsKey($parent)) {
      foreach ($child in $children[$parent]) {
        $found += $child
        $queue += [int]$child.ProcessId
      }
    }
  }
  return $found
}

function Get-CpuTicks([object[]]$Procs) {
  $sum = [int64]0
  foreach ($proc in $Procs) {
    $live = Get-Process -Id ([int]$proc.ProcessId) -ErrorAction SilentlyContinue
    if ($live) { $sum += $live.TotalProcessorTime.Ticks }
  }
  return $sum
}

function Capture-Stacks([object[]]$Procs, [string]$StackFile, [string]$Label) {
  Add-Content $StackFile -Value "`n### stacks for $Label $(Get-Date -Format o)" -Encoding utf8
  if (-not $script:Cdb) {
    Add-Content $StackFile -Value 'no cdb.exe was found on this runner; no stacks' -Encoding utf8
    Write-Output "[$Label] no cdb.exe found; stacks not taken"
    return
  }
  foreach ($proc in $Procs) {
    $exe = $proc.ExecutablePath
    $line = "process $($proc.ProcessId) $($proc.Name) $exe command: $($proc.CommandLine)"
    Add-Content $StackFile -Value $line -Encoding utf8
    Write-Output "[$Label] stack of process $($proc.ProcessId) $($proc.Name) $exe"
    & $script:Cdb -pv -p ([int]$proc.ProcessId) -c '~* kb; lm; q' 2>&1 |
      Add-Content $StackFile -Encoding utf8
    Add-Content $StackFile -Value '--- end of process stack' -Encoding utf8
  }
}

function ConvertTo-ArgLine([string[]]$Arguments) {
  $parts = foreach ($argument in $Arguments) {
    if ($argument -match '[\s"]') {
      '"' + ($argument -replace '"', '\"') + '"'
    } else {
      $argument
    }
  }
  return ($parts -join ' ')
}

# Starts one command, watches the processor time of the processes under it, and returns its end.
# On a declared wait it takes the stacks, ends those own processes and says so in the return value.
function Invoke-Watched([string]$Label, [string]$FilePath, [string[]]$Arguments, [string]$OutFile) {
  $errFile = "$OutFile.err"
  Write-Head "${Label}: start $FilePath $($Arguments -join ' ')"
  Write-Output "[$Label] output goes to $OutFile; a wait is six looks (five seconds apart) with the same test processes and no summed processor time between them"
  $root = Start-Process -FilePath $FilePath -ArgumentList (ConvertTo-ArgLine $Arguments) -RedirectStandardOutput $OutFile -RedirectStandardError $errFile -PassThru -WindowStyle Hidden
  $flat = 0
  $look = 0
  $lastKey = ''
  $lastCpu = [int64]-1
  $waited = $false
  $waiting = @()
  while (-not $root.HasExited) {
    Start-Sleep -Seconds 5
    $look++
    $desc = @(Get-Descendants $root.Id | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.StartsWith($Build) })
    $cpu = Get-CpuTicks $desc
    $key = (($desc | ForEach-Object { [int]$_.ProcessId } | Sort-Object) -join ',')
    if ($desc.Count -gt 0 -and $key -eq $lastKey -and $cpu -eq $lastCpu) { $flat++ } else { $flat = 0 }
    $lastKey = $key
    $lastCpu = $cpu
    Write-Output "[$Label] look ${look}: test processes $($desc.Count) [$key] summed processor ticks $cpu flat looks $flat"
    if ($flat -ge 6) {
      $waited = $true
      $waiting = $desc
      break
    }
    $root.Refresh()
  }
  if ($waited) {
    Write-Output "[$Label] waiting declared at look ${look}: no processor time between looks for $($waiting.Count) process(es); taking every thread's stack now"
    $stackFile = Join-Path $Evidence "$Label-stacks.txt"
    Capture-Stacks $waiting $stackFile $Label
    foreach ($proc in $waiting) {
      Write-Output "[$Label] ending own waiting process $($proc.ProcessId) $($proc.Name)"
      Stop-Process -Id ([int]$proc.ProcessId) -Force -ErrorAction SilentlyContinue
    }
    Write-Output "[$Label] ending own launcher process $($root.Id)"
    Stop-Process -Id $root.Id -Force -ErrorAction SilentlyContinue
    $root.WaitForExit(30000) | Out-Null
    Write-Output "[$Label] waited; stacks in $stackFile; output in $OutFile"
    return @{ ExitCode = $null; Waited = $true; StackFile = $stackFile }
  }
  $root.WaitForExit()
  $code = $root.ExitCode
  Write-Output "[$Label] finished at look $look with exit code $code; output in $OutFile"
  return @{ ExitCode = $code; Waited = $false; StackFile = $null }
}

function Invoke-Ctest([string]$Label, [string]$Regex, [int]$Jobs) {
  $ctest = (Get-Command ctest.exe -ErrorAction SilentlyContinue).Source
  if (-not $ctest) { $ctest = (Get-Command ctest -ErrorAction Stop).Source }
  $out = Join-Path $Evidence "$Label.txt"
  $argsList = @('--test-dir', $Build, '-V', "-j$Jobs", '--no-tests=error', '-R', $Regex)
  $result = Invoke-Watched $Label $ctest $argsList $out
  if (Test-Path "$out.err") {
    $errLines = Get-Content "$out.err"
    if ($errLines) { Add-Content $out -Value $errLines -Encoding utf8 }
  }
  Copy-LastTestLog $Label
  return $result
}

function Get-CtestVerdict([string]$OutFile, [string]$Name) {
  if (-not (Test-Path $OutFile)) { return 'no output file' }
  $hits = Get-Content $OutFile | Select-String -Pattern "Test #\d+: $([regex]::Escape($Name)) .*?(Passed|Failed|Timeout|SEGFAULT|Not Run)"
  if ($hits) { return $hits[-1].Line.Trim() }
  return 'no ctest verdict line in output'
}

function Invoke-DebuggerGroup {
  Write-Head 'Debugger: which debugger this runner has, and which symbols windows-x64-dev wrote'
  $log = Join-Path $Evidence 'debugger.txt'
  "runner: $env:COMPUTERNAME; image label: $env:ImageVersion; LLVM_ROOT: $env:LLVM_ROOT" | Add-Content $log -Encoding utf8
  if ($script:Cdb) {
    Write-Output "cdb.exe found at $($script:Cdb)"
    Add-Content $log -Value "cdb.exe: $($script:Cdb)" -Encoding utf8
    $version = & $script:Cdb -version 2>&1 | Select-Object -First 4
    $version | Add-Content $log -Encoding utf8
    $version | ForEach-Object { Write-Output "cdb: $_" }
  } else {
    Write-Output 'cdb.exe NOT found in the Windows SDK Debuggers folder of this runner'
    Add-Content $log -Value 'cdb.exe: not found' -Encoding utf8
  }
  $lldb = Join-Path $env:LLVM_ROOT 'bin\lldb.exe'
  if (Test-Path $lldb) {
    $lv = & $lldb --version 2>&1 | Select-Object -First 2
    Add-Content $log -Value "pinned-llvm lldb: $lldb`n$($lv -join "`n")" -Encoding utf8
    Write-Output "pinned LLVM lldb also present at $lldb (not used: the preset writes CodeView PDB, which cdb reads)"
  } else {
    Add-Content $log -Value "pinned-llvm lldb: no lldb.exe under $env:LLVM_ROOT\bin" -Encoding utf8
  }
  $exeNames = 'scfa_particle_upload_tests.exe', 'scfa_shell_mouse_tests.exe', 'scfa_fullscreen_window_tests.exe',
    'scfa_shell_tool_window_owner_tests.exe', 'scfa_core_tests.exe', 'scfa_launcher_files_tests.exe',
    'scfa_net_peer_transport_tests.exe'
  foreach ($exeName in $exeNames) {
    $exe = Get-ChildItem $Build -Recurse -Filter $exeName -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($exe) {
      $pdb = "$($exe.FullName -replace '\.exe$', '.pdb')"
      $pdbText = if (Test-Path $pdb) { "pdb $((Get-Item $pdb).Length) bytes" } else { 'pdb MISSING' }
      Add-Content $log -Value "$exeName : $($exe.FullName) ($($exe.Length) bytes); $pdbText" -Encoding utf8
      Write-Output "$exeName present; $pdbText"
    } else {
      Add-Content $log -Value "$exeName : not built" -Encoding utf8
      Write-Output "$exeName not found under build folder"
    }
  }
  if (-not $script:Cdb) {
    Add-Result 'debugger' 'missing' 'cdb.exe not found on this runner; groups A and C record stacks as not taken'
    exit 1
  }
  Add-Result 'debugger' 'cdb-found' $script:Cdb
}

function Invoke-GroupA {
  $names = 'particle_upload', 'shell_mouse', 'fullscreen_window', 'shell_tool_window_owner'
  Write-Head 'A1: the four silent tests together, as in the report (-j 4)'
  $together = Invoke-Ctest 'A-together' '^(particle_upload|shell_mouse|fullscreen_window|shell_tool_window_owner)$' 4
  if ($together.Waited) {
    foreach ($name in $names) {
      Add-Result $name 'waits-together' "stacks of every waiting process in $($together.StackFile); alone runs follow"
    }
  } else {
    foreach ($name in $names) {
      $verdict = Get-CtestVerdict (Join-Path $Evidence 'A-together.txt') $name
      Add-Result $name 'together-finished' $verdict
    }
  }
  $step = 2
  foreach ($name in $names) {
    Write-Head "A$step`: $name alone (-j 1, $step of 5 in A)"
    $alone = Invoke-Ctest "A-alone-$name" "^$name$" 1
    if ($alone.Waited) {
      Add-Result $name 'waits-alone' "stacks in $($alone.StackFile)"
    } else {
      $verdict = Get-CtestVerdict (Join-Path $Evidence "A-alone-$name.txt") $name
      Add-Result $name 'alone-finished' "exit $($alone.ExitCode); $verdict"
    }
    $step++
  }
}

function Invoke-GroupC {
  if (-not $script:Cdb) {
    foreach ($shard in 'launch_2', 'launch_3') {
      Add-Result $shard 'no-debugger' 'cdb.exe not found; shard not run under a debugger'
    }
    return
  }
  $ctest = (Get-Command ctest.exe -ErrorAction SilentlyContinue).Source
  if (-not $ctest) { $ctest = (Get-Command ctest -ErrorAction Stop).Source }
  $handler = '.lastevent; .exr -1; .ecxr; r; kb; ~* kb; lm; gn'
  $index = 1
  foreach ($shard in 'launch_2', 'launch_3') {
    Write-Head "C$index`: $shard under cdb with child processes followed ($index of 2 in C)"
    $out = Join-Path $Evidence "C-$shard.txt"
    $commands = "sxe -c `"$handler`" av; sxe -c `"$handler`" sov; g"
    $argsList = @('-o', '-G', '-c', $commands, $ctest, '--test-dir', $Build, '-V', '-j', '1', '--no-tests=error', '-R', "^$shard$")
    $result = Invoke-Watched "C-$shard" $script:Cdb $argsList $out
    if (Test-Path "$out.err") {
      $errLines = Get-Content "$out.err"
      if ($errLines) { Add-Content $out -Value $errLines -Encoding utf8 }
    }
    Copy-LastTestLog "C-$shard"
    $lastRun = 'no [ RUN ] line in output'
    $lastExc = 'no exception record in output'
    if (Test-Path $out) {
      $runs = Get-Content $out | Select-String -Pattern '\[ RUN\s+\]\s+(.*)'
      if ($runs) { $lastRun = $runs[-1].Matches[0].Groups[1].Value.Trim() }
      $excs = Get-Content $out | Select-String -Pattern 'ExceptionCode:\s+([0-9a-fA-F]+)'
      if ($excs) { $lastExc = $excs[-1].Matches[0].Groups[1].Value }
    }
    $state = if ($result.Waited) { 'waits-under-cdb' } else { "finished exit $($result.ExitCode)" }
    Add-Result $shard $state "last case: $lastRun; last exception code: $lastExc; whole cdb and test output in C-$shard.txt"
    $index++
  }
}

function Invoke-GroupD {
  Write-Head 'D1: data_folder alone, whole output'
  $run = Invoke-Ctest 'D' '^data_folder$' 1
  Write-Head 'D2: the fixture project it made, inspected as it stands'
  $made = Join-Path $Build 'data-folder-test/build'
  $inspect = Join-Path $Evidence 'D-inspect.txt'
  "ctest exit $($run.ExitCode); waited $($run.Waited)" | Add-Content $inspect -Encoding utf8
  if (-not (Test-Path $made)) {
    "no made project at $made" | Add-Content $inspect -Encoding utf8
    Add-Result 'data_folder' 'no-made-project' "ctest exit $($run.ExitCode); $made absent; see D-inspect.txt"
    return
  }
  $ninja = $null
  $cacheLine = Get-Content (Join-Path $made 'CMakeCache.txt') -ErrorAction SilentlyContinue |
    Select-String -Pattern '^CMAKE_MAKE_PROGRAM:[^=]+=(.+)$' | Select-Object -First 1
  if ($cacheLine) { $ninja = $cacheLine.Matches[0].Groups[1].Value.Trim() }
  if (-not $ninja -or -not (Test-Path $ninja)) {
    $cmd = Get-Command ninja.exe -ErrorAction SilentlyContinue
    if (-not $cmd) { $cmd = Get-Command ninja -ErrorAction SilentlyContinue }
    if ($cmd) { $ninja = $cmd.Source }
  }
  "ninja: $ninja" | Add-Content $inspect -Encoding utf8
  Write-Output "D2: ninja graph of $made with $ninja"
  foreach ($query in @('game', 'game_engine_data', 'game_data')) {
    Add-Content $inspect -Value "`n--- ninja -t query $query" -Encoding utf8
    & $ninja -C $made -t query $query 2>&1 | Add-Content $inspect -Encoding utf8
  }
  foreach ($target in @('game_engine_data', 'game_data')) {
    Add-Content $inspect -Value "`n--- ninja -t commands $target" -Encoding utf8
    & $ninja -C $made -t commands $target 2>&1 | Add-Content $inspect -Encoding utf8
  }
  Add-Content $inspect -Value "`n--- ninja -n -d explain game" -Encoding utf8
  & $ninja -C $made -n -d explain game 2>&1 | Add-Content $inspect -Encoding utf8
  Add-Content $inspect -Value "`n--- ninja -t targets all" -Encoding utf8
  & $ninja -C $made -t targets all 2>&1 | Add-Content $inspect -Encoding utf8
  Add-Content $inspect -Value "`n--- build.ninja lines naming the copy step" -Encoding utf8
  Get-Content (Join-Path $made 'build.ninja') |
    Select-String -Pattern 'game_engine_data|game-data|game_data|copy_directory' |
    ForEach-Object { Add-Content $inspect -Value $_.Line -Encoding utf8 }
  Add-Content $inspect -Value "`n--- generated CMakeLists.txt of the fixture, whole" -Encoding utf8
  Get-Content (Join-Path $Build 'data-folder-test/CMakeLists.txt') | Add-Content $inspect -Encoding utf8
  Add-Content $inspect -Value "`n--- every file below the made project" -Encoding utf8
  Get-ChildItem $made -Recurse -File | ForEach-Object {
    $_.FullName.Substring($made.Length) | Add-Content $inspect -Encoding utf8
  }
  $dest = Join-Path $made 'scfa'
  $destCount = @(Get-ChildItem $dest -Recurse -File -ErrorAction SilentlyContinue).Count
  Write-Output "D2: destination folder $dest holds $destCount file(s)"
  Add-Result 'data_folder' "ctest-exit-$($run.ExitCode)" "destination scfa folder holds $destCount file(s) after the run; graph, commands, explain, generated CMakeLists.txt and file list in D-inspect.txt"
}

function Invoke-GroupE {
  $five = @(
    @('ProgramFiles', 'fixture-programs'),
    @('ProgramFiles(x86)', 'fixture-programs-x86'),
    @('ProgramW6432', 'fixture-programs-x64'),
    @('ProgramData', 'fixture-program-data'),
    @('PROCESSOR_ARCHITECTURE', 'fixture-processor')
  )
  $cmakeExe = $null
  $cacheLine = Get-Content (Join-Path $Build 'CMakeCache.txt') -ErrorAction SilentlyContinue |
    Select-String -Pattern '^CMAKE_COMMAND:[^=]+=(.+)$' | Select-Object -First 1
  if ($cacheLine) { $cmakeExe = $cacheLine.Matches[0].Groups[1].Value.Trim() }
  if (-not $cmakeExe -or -not (Test-Path $cmakeExe)) {
    $cmakeExe = (Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
    if (-not $cmakeExe) { $cmakeExe = (Get-Command cmake -ErrorAction Stop).Source }
  }
  $verify = Get-ChildItem $Build -Recurse -Filter 'benchmark_build_evidence_tests.exe' -ErrorAction SilentlyContinue |
    Select-Object -First 1
  Write-Head 'E0: the two programs of the comparison'
  Write-Output "cmake: $cmakeExe ($(& $cmakeExe --version 2>&1 | Select-Object -First 1))"
  if ($verify) { Write-Output "verifier: $($verify.FullName)" } else { Write-Output 'verifier exe not found under the build folder' }

  Write-Head 'E1: the five values as a child sees them when launched through cmake -E env, as the fixture launches the verifier'
  $e1 = Join-Path $Evidence 'E1-cmake-env.txt'
  $envArgs = @()
  foreach ($pair in $five) { $envArgs += "$($pair[0])=$($pair[1])" }
  $delivered = & $cmakeExe -E env @envArgs -- $cmakeExe -E environment 2>&1
  $delivered | Add-Content $e1 -Encoding utf8
  $e1Summary = @()
  foreach ($pair in $five) {
    $hit = $delivered | Where-Object { $_ -like "$($pair[0])=*" } | Select-Object -First 1
    if ($hit) {
      Add-Content $e1 -Value "DELIVERED $($pair[0]) -> $hit" -Encoding utf8
      $e1Summary += "$($pair[0])=$hit"
    } else {
      Add-Content $e1 -Value "MISSING $($pair[0]) (wanted $($pair[0])=$($pair[1]))" -Encoding utf8
      $e1Summary += "$($pair[0])=MISSING"
      Write-Output "E1: $($pair[0]) did not arrive through cmake -E env"
    }
  }

  Write-Head 'E2: the same verifier with the five values inherited directly from this process'
  $e2 = Join-Path $Evidence 'E2-direct.txt'
  $scratch = Join-Path $Evidence 'scratch'
  New-Item -ItemType Directory -Force $scratch | Out-Null
  foreach ($pair in $five) {
    [Environment]::SetEnvironmentVariable($pair[0], $pair[1], 'Process')
  }
  [Environment]::SetEnvironmentVariable('SCFA_BENCHMARK_TEST_WINDOWS_ENVIRONMENT', '1', 'Process')
  [Environment]::SetEnvironmentVariable('SCFA_BENCHMARK_TEST_SCRATCH', $scratch, 'Process')
  $e2Code = 'verifier not run'
  if ($verify) {
    & $verify.FullName 2>&1 | Add-Content $e2 -Encoding utf8
    $e2Code = $LASTEXITCODE
  }
  $e2Lost = (Get-Content $e2 -ErrorAction SilentlyContinue | Select-String -Pattern 'lost a Visual Studio discovery variable') -ne $null
  Write-Output "E2: direct verifier exit $e2Code; lost-variable refusal present: $e2Lost"

  Write-Head 'E3: the verifier through cmake -E env, exactly the fixture launch of tests/launch/benchmark-suite.cmake'
  $e3 = Join-Path $Evidence 'E3-through-cmake.txt'
  $e3Code = 'verifier not run'
  if ($verify) {
    $e3Args = @('-E', 'env') + $envArgs + @('SCFA_BENCHMARK_TEST_WINDOWS_ENVIRONMENT=1', "SCFA_BENCHMARK_TEST_SCRATCH=$scratch", $verify.FullName)
    & $cmakeExe @e3Args 2>&1 | Add-Content $e3 -Encoding utf8
    $e3Code = $LASTEXITCODE
  }
  $e3Lost = (Get-Content $e3 -ErrorAction SilentlyContinue | Select-String -Pattern 'lost a Visual Studio discovery variable') -ne $null
  Write-Output "E3: verifier through cmake -E env exit $e3Code; lost-variable refusal present: $e3Lost"

  Add-Result 'build_benchmark_suite' 'compared' "E1 through cmake -E env: $($e1Summary -join '; '). E2 direct: exit $e2Code, lost-variable refusal $e2Lost. E3 through cmake -E env: exit $e3Code, lost-variable refusal $e3Lost. Whole outputs in E1-cmake-env.txt, E2-direct.txt, E3-through-cmake.txt"
}

function Invoke-GroupF {
  $index = 1
  foreach ($name in 'core', 'launcher_files', 'net_peer_transport') {
    Write-Head "F$index`: $name alone, whole output ($index of 3 in F)"
    $run = Invoke-Ctest "F-$name" "^$name$" 1
    $out = Join-Path $Evidence "F-$name.txt"
    $first = 'no failure line found in output'
    if (Test-Path $out) {
      $hits = Get-Content $out | Select-String -Pattern 'FAILED|Failure|\[  FAILED  \]|error|Error|fault' | Select-Object -First 3
      if ($hits) { $first = ($hits | ForEach-Object { $_.Line.Trim() }) -join ' | ' }
    }
    $verdict = Get-CtestVerdict $out $name
    $state = if ($run.Waited) { 'waits' } else { "finished exit $($run.ExitCode)" }
    Add-Result $name $state "$verdict; first failure lines: $first; whole output in F-$name.txt"
    $index++
  }
}

function Invoke-SummaryGroup {
  Write-Head 'Summary: one line per test, and the kept LastTest.log whole'
  Copy-LastTestLog 'final'
  $order = 'particle_upload', 'shell_mouse', 'fullscreen_window', 'shell_tool_window_owner',
    'launch_2', 'launch_3', 'data_folder', 'build_benchmark_suite', 'core', 'launcher_files', 'net_peer_transport'
  $rows = @{}
  if (Test-Path $Results) {
    foreach ($line in Get-Content $Results) {
      $parts = $line -split "`t", 3
      if ($parts.Count -ge 2) { $rows[$parts[0]] = $line }
    }
  }
  $table = @('| Test | Verdict | Evidence (causes-evidence/) |', '| --- | --- | --- |')
  foreach ($name in $order) {
    if ($rows.ContainsKey($name)) {
      $parts = $rows[$name] -split "`t", 3
      $detail = if ($parts.Count -ge 3) { $parts[2] } else { '' }
      if ($detail.Length -gt 220) { $detail = $detail.Substring(0, 220) }
      $table += "| $name | $($parts[1]) | $detail |"
    } else {
      $table += "| $name | no result recorded | group did not report this test |"
    }
  }
  $table += ''
  $table += 'fit_pass is settled and left out. Each group kept its own whole LastTest.log beside the final one.'
  $table | ForEach-Object { Write-Output $_ }
  if ($env:GITHUB_STEP_SUMMARY) {
    $table | Add-Content $env:GITHUB_STEP_SUMMARY -Encoding utf8
  }
  Get-ChildItem $Evidence -File | ForEach-Object {
    Write-Output "evidence file $($_.Name) ($($_.Length) bytes)"
  }
}

switch ($Group) {
  'Debugger' { Invoke-DebuggerGroup }
  'A' { Invoke-GroupA }
  'C' { Invoke-GroupC }
  'D' { Invoke-GroupD }
  'E' { Invoke-GroupE }
  'F' { Invoke-GroupF }
  'Summary' { Invoke-SummaryGroup }
}
Write-Output "=== group $Group done ==="

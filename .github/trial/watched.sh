#!/bin/bash
# watched.sh <minutes> <log> <command>...: for a trial or a measurement of ours, never for a pull request. Runs the
# command with its output live here and in <log>. When <minutes> pass in which nothing is printed AND next to no processor
# time is used, it stands: it writes what runs and the stack of every thread, and ends it. Below ctest only the test that
# stands ends, and the others go on; everything else ends as a whole, at once, with status 75. A command that computes
# without a word is left alone, however long it takes: this is no limit of time.
# Needs gdb or lldb for the stacks; in a container: options: --cap-add SYS_PTRACE --security-opt seccomp=unconfined
# LOOK=<seconds> between two looks, 10 without it.
set -o pipefail
keeper=$(dirname "$0")/../run-lifetime
if [ -x "$keeper" ] && [ "${SCFA_LIFETIME_ENTRY-}" != "${SCFA_RUN_OWNER-none}" ]; then
  export SCFA_LIFETIME_ENTRY=$$
  exec "$keeper" --signal-status 143 -- /bin/bash "$0" "$@"
fi
unset SCFA_LIFETIME_ENTRY
minutes=$1 log=$2; shift 2
: > "$log" || exit 1
look=${LOOK:-10}
watch_command() {
  # Programs leave the tree and go on: Wine starts each game with launchd as its parent. They are known by this mark, which
  # they inherit, or by their process group, where Wine hides the mark: so the command gets a group of its own.
  mark="of-$$-$(date +%s)"
  set -m
  SCFA_WATCHED="${SCFA_WATCHED:-}:$mark:" "$@" &
  main=$!
  set +m
  case $(uname -s) in MINGW* | MSYS* | CYGWIN*) windows=1 share=20 ;; *) windows='' share=2 ;; esac
  below() {
    local c
    for c in $(pgrep -P "$1" 2> /dev/null); do
      echo "$c"
      below "$c"
    done
  }
  marked() { # the programs with the mark, the shells of this script not among them
    if [ -d /proc/self ]; then
      grep -lsaF ":$mark:" /proc/[0-9]*/environ 2> /dev/null | cut -d/ -f3
    else ps -Eww -axo pid=,command= 2> /dev/null | awk -v tag=":$mark:" 'index($0, tag) && !index($0, "awk -v tag=") {print $1}'; fi
  }
  all() {
    local known own
    known=$( (
      echo "$main"
      below "$main"
      marked
    ) | sort -un | paste -sd, -)
    own=$(ps -o pgid= -p $$ | tr -d ' ')
    ps -axo pid=,pgid= | awk -v known="$known" -v own="$own" '
    BEGIN { n = split(known, a, ","); for (i = 1; i <= n; i++) mine[a[i]] = 1 }
    { group[$1] = $2 } END { for (p in group) if (p in mine && group[p] != own) groups[group[p]] = 1
      for (p in group) if (p in mine || group[p] in groups) print p }'
  }
  end_owned() {
    local child
    while IFS= read -r child; do
      if [[ "$child" =~ ^[1-9][0-9]*$ ]]; then kill -9 "$child" 2> /dev/null; fi
    done
  }
  trap 'all | end_owned; exit 143' TERM INT HUP # what is told to stop takes its programs along
  # Processor seconds of the command and all below it that live; on Windows of the whole machine, as its shell knows no tree.
  used() {
    if [ -n "$windows" ]; then
      powershell -NoProfile -Command '[int64](Get-Process | Where-Object Name -ne Idle | Measure-Object CPU -Sum).Sum' | tr -d '\r'
    else
      local ids
      ids=$(all | paste -sd, -)
      ps -o time= -p "$ids" 2> /dev/null |
        awk '{ n = split($1, a, /[-:]/); s = a[n]; m = 60; for (i = n - 1; i > 0; i--) { s += a[i] * m; m *= (m == 3600 ? 24 : 60) } t += s } END { printf "%d\n", t }'
    fi
  }
  size=0 quiet=0 worked=0 before=$(used)
  while kill -0 "$main" 2> /dev/null; do
    sleep "$look"
    now=$(stat -c %s "$log" 2> /dev/null || stat -f %z "$log")
    after=$(used)
    # A program that ended takes its time with it, so only what is added between two looks counts.
    [ "${after:-0}" -gt "${before:-0}" ] && worked=$((worked + after - before))
    before=$after
    if [ "$now" != "$size" ]; then
      size=$now quiet=0 worked=0; continue
    fi
    quiet=$((quiet + look))
    [ "$quiet" -ge $((minutes * 60)) ] || continue
    if [ $((worked * 100)) -ge $((quiet * share)) ]; then
      quiet=0 worked=0; continue
    fi
    last=$(tail -n 1 "$log" | cut -c1-200)
    echo "FINDING stands: no output and $worked s of processor time in $quiet s; last line: $last"
    if [ -n "$windows" ]; then
      powershell -NoProfile -Command 'Get-CimInstance Win32_Process | Sort-Object CreationDate -Descending | Select-Object -First 15 ProcessId, ParentProcessId, CommandLine | Format-Table -Wrap' | cut -c1-200
      ps -ef | cut -c1-160
      winpid=$(cat "/proc/$main/winpid")
      taskkill //F //T //PID "$winpid" > /dev/null 2>&1
      kill -9 "$main" 2> /dev/null; exit 75
    fi
    tests=
    for p in $(all); do
      ps -o pid=,ppid=,etime=,time=,stat=,args= -p "$p" | cut -c1-220
      program=$(ps -o comm= -p "$p") || continue
      if [ "${program##*/}" == ctest ]; then
        children=$(pgrep -P "$p") || continue
        tests="$tests $children"
      fi
    done
    ends=${tests// /}
    [ -n "$ends" ] || tests=$(all)
    for t in $tests; do
      for p in $t $([ -n "$ends" ] && below "$t"); do
        program=$(ps -o comm= -p "$p") || continue
        case ${program##*/} in
          sleep | bash | sh | tee | '') continue ;;
          *) args=$(ps -o args= -p "$p" | cut -c1-160) || continue ;;
        esac
        echo "== stacks of $p: $args"
        if command -v gdb > /dev/null; then gdb -p "$p" -batch -ex 'thread apply all bt 30' 2> /dev/null; else lldb -p "$p" --batch -o 'bt all' 2> /dev/null; fi |
          grep -aE '^(Thread|#|\*? *thread|\*? *frame)' | cut -c1-200 | head -150
      done
    done
    for t in $tests; do
      args=$(ps -o args= -p "$t" | cut -c1-200)
      echo "FINDING ended because it stood: $args"
      below "$t" | end_owned
      kill -9 "$t" 2> /dev/null
    done
    [ -n "$ends" ] || exit 75
    size=$(stat -c %s "$log" 2> /dev/null || stat -f %z "$log") quiet=0 worked=0
  done
  wait "$main"
}

# Check the writer too, and wait for it to flush before the caller can read the log.
# On a signal the first member of our single pipeline owns the trial and its children.
stop_watch() {
  local watcher
  watcher=$(jobs -p)
  if [[ "$watcher" =~ ^[1-9][0-9]*$ ]]; then kill -TERM "$watcher" 2> /dev/null; fi
  wait
  exit 143
}
trap stop_watch TERM INT HUP
watch_command "$@" 2>&1 | tee -a "$log" &
writer=$!
wait "$writer"

#!/bin/bash
export PATH="/c/Program Files/nodejs:$PATH"
export GHIDRA_INSTALL_DIR='C:\ghidra'
export JAVA_HOME='D:\Android\jdk-21.0.12.1+1'
DLL='C:\new_tdx64\TDXCtrlMore100_x64.dll'
OUTDIR=/c/new_tdx64_reversed/decompiled
mkdir -p "$OUTDIR"
: > "$OUTDIR/manifest.txt"
i=0
while IFS= read -r sym; do
  [ -z "$sym" ] && continue
  i=$((i+1))
  safe=$(printf '%s' "$sym" | sed -E 's/^\?([^@]+)@([^@]+)@.*/\2_\1/; s/[^A-Za-z0-9_]/_/g')
  echo "$i|$safe|$sym" >> "$OUTDIR/manifest.txt"
  t0=$(date +%s)
  rea decompile "$DLL" --procedure "$sym" --provider ghidra --snapshot tdx_chart --json > "$OUTDIR/raw_$i.json" 2> "$OUTDIR/raw_$i.err"
  rc=$?
  t1=$(date +%s)
  sz=$(wc -c < "$OUTDIR/raw_$i.json" 2>/dev/null)
  echo "[$i] $safe rc=$rc ${sz}B $((t1-t0))s"
done < /c/new_tdx64_reversed/_tools/targets.txt
echo "ALL_DONE"

# unit-tests.sh WORKDIR FILE.. : tests/run-offline-tests.sh for the named files of tests/game only, at most 6 compilers (run inside the slice's builder)
W=$1; shift; P=$(printf '|%s' "$@"); mkdir -p "$W"
sed -e "s#find \$S/tests -name '\*.cpp' | sort#find \$S/tests -name '*.cpp' | grep -E '/(${P:1})\\\\.cpp\$' | sort#" -e 's/"\$(nproc)"/6/' /src/tests/run-offline-tests.sh > "$W/run.sh"
bash "$W/run.sh" "$W"

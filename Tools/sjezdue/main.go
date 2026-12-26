// sjezdue is the single entry point for every task in this repo: go run ./Tools/sjezdue <command>
package main

import (
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"time"
)

const usage = `usage: go run ./Tools/sjezdue <command>

  doctor                               check the machine, write docs/verdikt/env.yaml
  test                                 spec gen check + selftest + sim golden + ue test (when the engine exists)
  spec sync --from <Sjezd> [--rev r]   copy the three input files at a git revision, write the lock
  spec check --from <Sjezd>            compare the lock with HEAD of Sjezd
  spec gen                             refsim -> Spec/sjezd_spec.json -> Spec.gen.h
  sim build | run <name> | golden | hash | selftest
  ue build | test | bake | levels | editor | run <map> | package --platform mac|ios|android | smoke
  ue shots | bench | video [--tier Plynula|Wow]
  mcp tools | call <tool> [json]       talk to the running editor
  metrics add <key> <value>
  progress                             plans/progress.yaml -> PROGRESS.md`

func main() {
	if err := os.Chdir(repoRoot()); err != nil {
		fail(err)
	}
	args := os.Args[1:]
	if len(args) == 0 {
		fmt.Println(usage)
		os.Exit(2)
	}
	start := time.Now()
	if err := run(args); err != nil {
		fail(err)
	}
	if err := recordDuration(args, time.Since(start)); err != nil {
		fail(err)
	}
}

func run(args []string) error {
	sub, rest := "", []string(nil)
	if len(args) > 1 {
		sub, rest = args[1], args[2:]
	}
	switch args[0] {
	case "doctor":
		return doctor()
	case "test":
		return testAll()
	case "progress":
		return progress()
	case "spec":
		switch sub {
		case "sync":
			return specSync(flag(rest, "--from"), flag(rest, "--rev"))
		case "check":
			return specCheck(flag(rest, "--from"))
		case "gen":
			return specGen()
		}
	case "sim":
		switch sub {
		case "build":
			return simBuild()
		case "golden":
			return simGolden()
		case "run":
			if len(rest) == 1 {
				return simExec("--run", rest[0])
			}
		case "hash":
			return simExec("--hash")
		case "selftest":
			return simExec("--selftest")
		}
	case "ue":
		return ue(sub, rest)
	case "mcp":
		return mcp(sub, rest)
	case "metrics":
		if sub == "add" && len(rest) == 2 {
			return metricsAdd(rest[0], rest[1])
		}
	}
	return fmt.Errorf("unknown command\n\n%s", usage)
}

func testAll() error {
	if err := checkCorePurity(); err != nil {
		return err
	}
	if err := specGenCheck(); err != nil {
		return err
	}
	if err := simGolden(); err != nil { // builds simcli
		return err
	}
	if err := simExec("--selftest"); err != nil {
		return err
	}
	if _, err := enginePath(); err != nil {
		fmt.Println("ue test: SKIPPED,", err)
		return nil
	}
	return ue("test", nil)
}

func repoRoot() string {
	dir, err := os.Getwd()
	if err != nil {
		fail(err)
	}
	for d := dir; ; d = filepath.Dir(d) {
		if _, err := os.Stat(filepath.Join(d, "SjezdUE.uproject")); err == nil {
			return d
		}
		if d == filepath.Dir(d) {
			fail(fmt.Errorf("SjezdUE.uproject not found above %s", dir))
		}
	}
}

func flag(args []string, name string) string {
	for i, a := range args {
		if a == name && i+1 < len(args) {
			return args[i+1]
		}
	}
	return ""
}

func command(name string, args ...string) *exec.Cmd {
	c := exec.Command(name, args...)
	c.Stdout, c.Stderr = os.Stdout, os.Stderr
	return c
}

func fail(err error) {
	fmt.Fprintln(os.Stderr, "sjezdue:", err)
	os.Exit(1)
}

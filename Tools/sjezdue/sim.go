package main

import (
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"math"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"strconv"
	"strings"
)

const simcli = "run/simcli"

func simBuild() error {
	if err := os.MkdirAll("run", 0o755); err != nil {
		return err
	}
	src, err := filepath.Glob("Source/SjezdSim/Private/*.cpp")
	if err != nil {
		return err
	}
	args := []string{"-std=c++20", "-O2", "-ffp-contract=off", "-fno-exceptions", "-fno-rtti", "-Wall", "-Wextra", "-Werror",
		"-ISource/SjezdSim/Public", "-ITools/simcli", "-o", simcli}
	for _, f := range src {
		if filepath.Base(f) != "SjezdSimModule.cpp" { // the only file with an engine macro
			args = append(args, f)
		}
	}
	return command("clang++", append(args, "Tools/simcli/main.cpp", "Tools/simcli/tests.cpp")...).Run()
}

func simExec(args ...string) error {
	if _, err := os.Stat(simcli); err != nil {
		if err := simBuild(); err != nil {
			return err
		}
	}
	return command("./"+simcli, args...).Run()
}

type goldenRun struct {
	Finished bool
	Crash    *string
	Time     float64
	Splits   []float64
	Vmax     float64
	VFin     float64 `json:"v_fin"`
	Gmax     float64
	Missed   *int
	Hits     *int
	LipHits  *int     `json:"lip_hits"`
	BetaMax  *float64 `json:"beta_max"`
	VClock   *float64 `json:"v_clock"`
	Jumps    []struct {
		S, Length, Air float64
		VImp           float64 `json:"v_imp"`
		Pre            float64
	}
}

func simGolden() error {
	if err := simBuild(); err != nil {
		return err
	}
	have, err := exec.Command("./"+simcli, "--json").Output()
	if err != nil {
		return err
	}
	want, err := os.ReadFile(goldenPath)
	if err != nil {
		return err
	}
	var h, w map[string]goldenRun
	if err := json.Unmarshal(have, &h); err != nil {
		return fmt.Errorf("simcli output: %w", err)
	}
	if err := json.Unmarshal(want, &w); err != nil {
		return err
	}
	bad := 0
	for name, g := range w {
		r, ok := h[name]
		if !ok {
			fmt.Printf("%s: missing\n", name)
			bad++
			continue
		}
		if errs := compareRun(r, g); len(errs) > 0 {
			bad++
			fmt.Printf("%s: %s\n", name, strings.Join(errs, "; "))
		}
	}
	fmt.Printf("golden: %d/%d within tolerance", len(w)-bad, len(w))
	if bytes.Equal(have, want) {
		fmt.Print(", output identical to refsim")
	}
	fmt.Println()
	if bad > 0 || len(h) != len(w) {
		return errors.New("golden runs failed")
	}
	return nil
}

// kind of the crash and, when the text has one, its place
var crashPlace = regexp.MustCompile(`^(.*?) (?:u=\S+ )?(?:v_imp=|s=(\d+))`)

// compareRun applies the tolerances of spec ch. 16.1.
func compareRun(r, g goldenRun) []string {
	var errs []string
	near := func(what string, a, b, tol float64) {
		if math.IsNaN(a) || math.Abs(a-b) > tol+1e-9 {
			errs = append(errs, fmt.Sprintf("%s %g, golden %g", what, a, b))
		}
	}
	count := func(what string, a, b *int) {
		if (a == nil) != (b == nil) || (a != nil && *a != *b) {
			errs = append(errs, what+" differs")
		}
	}
	opt := func(what string, a, b *float64, tol float64) {
		if (a == nil) != (b == nil) {
			errs = append(errs, what+" missing")
		} else if a != nil {
			near(what, *a, *b, tol)
		}
	}
	if r.Finished != g.Finished {
		errs = append(errs, "finished differs")
	}
	if (r.Crash == nil) != (g.Crash == nil) {
		errs = append(errs, "crash differs")
	} else if g.Crash != nil {
		a, b := crashPlace.FindStringSubmatch(*r.Crash), crashPlace.FindStringSubmatch(*g.Crash)
		if a == nil || b == nil || a[1] != b[1] {
			errs = append(errs, fmt.Sprintf("crash %q, golden %q", *r.Crash, *g.Crash))
		} else if b[2] != "" {
			sa, _ := strconv.ParseFloat(a[2], 64)
			sb, _ := strconv.ParseFloat(b[2], 64)
			near("crash s", sa, sb, 5)
		}
	}
	near("time", r.Time, g.Time, 0.02)
	if len(r.Splits) != len(g.Splits) {
		errs = append(errs, "split count differs")
	} else {
		for i := range g.Splits {
			near(fmt.Sprintf("split %d", i+1), r.Splits[i], g.Splits[i], 0.02)
		}
	}
	near("vmax", r.Vmax, g.Vmax, 0.3)
	near("v_fin", r.VFin, g.VFin, 0.3)
	near("gmax", r.Gmax, g.Gmax, 0.03)
	count("missed", r.Missed, g.Missed)
	count("hits", r.Hits, g.Hits)
	count("lip_hits", r.LipHits, g.LipHits)
	opt("beta_max", r.BetaMax, g.BetaMax, 0.5) // the spec gives no tolerance for beta
	opt("v_clock", r.VClock, g.VClock, 0.3)
	if len(r.Jumps) != len(g.Jumps) {
		errs = append(errs, "jump count differs")
	} else {
		for i := range g.Jumps {
			near(fmt.Sprintf("jump %d length", i+1), r.Jumps[i].Length, g.Jumps[i].Length, 0.5)
			near(fmt.Sprintf("jump %d prejump", i+1), r.Jumps[i].Pre, g.Jumps[i].Pre, 0)
		}
	}
	return errs
}

var include = regexp.MustCompile(`(?m)^\s*#\s*include\s*([<"])([^>"]+)`)

// checkCorePurity: SjezdSim may include only the standard library and itself (UR2).
func checkCorePurity() error {
	var files []string
	for _, p := range []string{"Source/SjezdSim/Private/*.cpp", "Source/SjezdSim/Private/*.h", "Source/SjezdSim/Public/SjezdSim/*.h"} {
		m, err := filepath.Glob(p)
		if err != nil {
			return err
		}
		files = append(files, m...)
	}
	for _, f := range files {
		if filepath.Base(f) == "SjezdSimModule.cpp" {
			continue
		}
		data, err := os.ReadFile(f)
		if err != nil {
			return err
		}
		if strings.HasSuffix(f, ".cpp") && !bytes.Contains(data, []byte("#pragma STDC FP_CONTRACT OFF")) {
			return fmt.Errorf("%s: FP_CONTRACT pragma missing", f)
		}
		for _, m := range include.FindAllStringSubmatch(string(data), -1) {
			if m[1] == "\"" && !strings.HasPrefix(m[2], "SjezdSim/") || m[1] == "<" && strings.Contains(m[2], ".") {
				return fmt.Errorf("%s: include %s is not allowed in the core", f, m[2])
			}
		}
	}
	return nil
}

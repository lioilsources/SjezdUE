package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"time"
)

const (
	refsimPath = "Spec/ref/sjezd_refsim.py"
	goldenPath = "Spec/ref/sjezd_golden.json"
	planPath   = "Spec/SJEZD_PLAN.md"
	lockPath   = "Spec/SPEC_LOCK.json"
	specPath   = "Spec/sjezd_spec.json"
	genPath    = "Source/SjezdSim/Public/SjezdSim/Spec.gen.h"
)

// target -> paths in the Sjezd repo, first existing wins (the plan is being renamed there)
var specFiles = []struct {
	dst string
	src []string
}{
	{planPath, []string{"plans/SJEZD_PLAN.md", "plans/00-SJEZD_PLAN.md"}},
	{refsimPath, []string{"plans/ref/sjezd_refsim.py"}},
	{goldenPath, []string{"plans/ref/sjezd_golden.json"}},
}

type specLock struct {
	SourceRepo string            `json:"source_repo"`
	SourceRev  string            `json:"source_rev"`
	SyncedAt   string            `json:"synced_at"`
	SpecID     string            `json:"spec_id"`
	SHA256     map[string]string `json:"sha256"`
}

func specAt(from, rev string) (map[string][]byte, string, error) {
	if from == "" {
		return nil, "", errors.New("--from <path to Sjezd> is required")
	}
	if rev == "" {
		rev = "HEAD"
	}
	sha, err := exec.Command("git", "-C", from, "rev-parse", rev+"^{commit}").Output()
	if err != nil {
		return nil, "", fmt.Errorf("revision %s not found in %s", rev, from)
	}
	full := strings.TrimSpace(string(sha))
	files := map[string][]byte{}
	for _, f := range specFiles {
		for _, src := range f.src {
			if data, err := exec.Command("git", "-C", from, "show", full+":"+src).Output(); err == nil {
				files[f.dst] = data
				break
			}
		}
		if files[f.dst] == nil {
			return nil, "", fmt.Errorf("%s missing at %s", f.src[0], full)
		}
	}
	return files, full, nil
}

func specID(files map[string][]byte) string {
	h := sha256.New()
	h.Write(files[refsimPath])
	h.Write(files[goldenPath])
	return fmt.Sprintf("%x", h.Sum(nil))[:8]
}

func specSync(from, rev string) error {
	files, sha, err := specAt(from, rev)
	if err != nil {
		return err
	}
	lock := specLock{SourceRepo: "lioilsources/Sjezd", SourceRev: sha, SyncedAt: time.Now().Format("2006-01-02"),
		SpecID: specID(files), SHA256: map[string]string{}}
	for dst, data := range files {
		if err := os.MkdirAll(filepath.Dir(dst), 0o755); err != nil {
			return err
		}
		if err := os.WriteFile(dst, data, 0o644); err != nil {
			return err
		}
		lock.SHA256[dst] = fmt.Sprintf("%x", sha256.Sum256(data))
	}
	out, err := exec.Command("python3", "-I", refsimPath, "--json").Output()
	if err != nil {
		return fmt.Errorf("refsim: %w", err)
	}
	if !bytes.Equal(out, files[goldenPath]) {
		return errors.New("refsim --json does not reproduce sjezd_golden.json")
	}
	data, err := json.MarshalIndent(lock, "", "  ")
	if err != nil {
		return err
	}
	if err := os.WriteFile(lockPath, append(data, '\n'), 0o644); err != nil {
		return err
	}
	fmt.Printf("spec %s from %s, refsim reproduces the golden values\n", lock.SpecID, sha[:7])
	return nil
}

func readLock() (specLock, error) {
	var lock specLock
	data, err := os.ReadFile(lockPath)
	if err != nil {
		return lock, err
	}
	return lock, json.Unmarshal(data, &lock)
}

// checkLock proves nobody edited Spec/ by hand.
func checkLock() (specLock, error) {
	lock, err := readLock()
	if err != nil {
		return lock, err
	}
	for path, want := range lock.SHA256 {
		data, err := os.ReadFile(path)
		if err != nil {
			return lock, err
		}
		if fmt.Sprintf("%x", sha256.Sum256(data)) != want {
			return lock, fmt.Errorf("%s differs from %s, use spec sync", path, lockPath)
		}
	}
	return lock, nil
}

func specCheck(from string) error {
	lock, err := checkLock()
	if err != nil {
		return err
	}
	files, sha, err := specAt(from, "")
	if err != nil {
		return err
	}
	if id := specID(files); id != lock.SpecID {
		fmt.Printf("NEW SPEC: locked %s, Sjezd %s has %s\n", lock.SpecID, sha[:7], id)
		return nil
	}
	fmt.Printf("spec %s is current (Sjezd %s)\n", lock.SpecID, sha[:7])
	return nil
}

func specBuild() (spec, header []byte, err error) {
	lock, err := checkLock()
	if err != nil {
		return nil, nil, err
	}
	c := exec.Command("python3", "-I", "Tools/spec/dump_spec.py", refsimPath)
	c.Stderr = os.Stderr
	spec, err = c.Output()
	if err != nil {
		return nil, nil, fmt.Errorf("dump_spec.py: %w", err)
	}
	header, err = specHeader(spec, lock.SpecID)
	return spec, header, err
}

func specGen() error {
	spec, header, err := specBuild()
	if err != nil {
		return err
	}
	if err := os.WriteFile(specPath, spec, 0o644); err != nil {
		return err
	}
	if err := os.WriteFile(genPath, header, 0o644); err != nil {
		return err
	}
	fmt.Println("written", specPath, genPath)
	return nil
}

func specGenCheck() error {
	spec, header, err := specBuild()
	if err != nil {
		return err
	}
	for path, want := range map[string][]byte{specPath: spec, genPath: header} {
		if have, _ := os.ReadFile(path); !bytes.Equal(have, want) {
			return fmt.Errorf("%s is stale, run spec gen", path)
		}
	}
	fmt.Println("spec gen: up to date")
	return nil
}

package main

import (
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"runtime"
	"strconv"
	"strings"
	"syscall"

	"gopkg.in/yaml.v3"
)

const localConfig = "Tools/sjezdue/local.yaml" // not in git: engine: <path>

// enginePath: SJEZDUE_ENGINE, then local.yaml, then the default launcher location.
func enginePath() (string, error) {
	dir := os.Getenv("SJEZDUE_ENGINE")
	if data, err := os.ReadFile(localConfig); dir == "" && err == nil {
		var c struct {
			Engine string `yaml:"engine"`
		}
		if err := yaml.Unmarshal(data, &c); err != nil {
			return "", fmt.Errorf("%s: %w", localConfig, err)
		}
		dir = c.Engine
	}
	if dir == "" {
		dir = "/Users/Shared/Epic Games/UE_5.9"
	}
	if _, err := os.Stat(filepath.Join(dir, "Engine", "Build", "Build.version")); err != nil {
		return "", errors.New("Unreal Engine not found, set SJEZDUE_ENGINE or " + localConfig)
	}
	return dir, nil
}

// ue wraps the engine command lines of plan ch. 5.4. NOT verified against 5.9 yet (no engine on the machine).
func ue(sub string, args []string) error {
	engine, err := enginePath()
	if err != nil {
		return err
	}
	root, err := os.Getwd()
	if err != nil {
		return err
	}
	project := filepath.Join(root, "SjezdUE.uproject")
	batch := filepath.Join(engine, "Engine/Build/BatchFiles")
	editor := filepath.Join(engine, "Engine/Binaries/Mac/UnrealEditor")
	switch sub {
	case "build":
		return command(filepath.Join(batch, "Mac/Build.sh"), "SjezdUEEditor", "Mac", "Development", "-project="+project).Run()
	case "test":
		return command(editor+"-Cmd", project, "-ExecCmds=Automation RunTests Sjezd; Quit", "-unattended", "-nopause", "-nosplash",
			"-nullrhi", "-stdout", "-FullStdOutLogOutput", "-ReportExportPath="+filepath.Join(root, "run/ue-test")).Run()
	case "editor":
		return command(editor, project).Run()
	case "run":
		if len(args) == 1 {
			return command(editor, project, "/Game/Maps/"+args[0], "-game", "-windowed", "-ResX=1920", "-ResY=1200").Run()
		}
	case "package":
		platform := map[string]string{"mac": "Mac", "ios": "IOS", "android": "Android"}[flag(args, "--platform")]
		if platform != "" {
			return command(filepath.Join(batch, "RunUAT.sh"), "BuildCookRun", "-project="+project, "-platform="+platform,
				"-clientconfig=Development", "-build", "-cook", "-stage", "-pak", "-archive",
				"-archivedirectory="+filepath.Join(root, "run/package"), "-nop4", "-utf8output").Run()
		}
	}
	return errors.New("usage: ue build | test | editor | run <map> | package --platform mac|ios|android")
}

type check struct {
	Name  string `yaml:"name"`
	Value string `yaml:"value"`
	OK    bool   `yaml:"ok"`
	Note  string `yaml:"note,omitempty"`
}

var version = regexp.MustCompile(`\d+(\.\d+)+`)

func toolVersion(name string, args ...string) string {
	out, err := exec.Command(name, args...).Output()
	if err != nil {
		return ""
	}
	return version.FindString(string(out))
}

func commandOutput(name string, args ...string) string {
	out, _ := exec.Command(name, args...).Output()
	return strings.TrimSpace(string(out))
}

func major(v string) int {
	n, _ := strconv.Atoi(strings.SplitN(v, ".", 2)[0])
	return n
}

// doctor compares the machine with plan ch. 5.1. It never writes local paths, the repo may become public.
func doctor() error {
	var checks []check
	add := func(name, value string, ok bool, note string) {
		if ok {
			note = ""
		}
		checks = append(checks, check{name, value, ok, note})
	}
	macos := toolVersion("sw_vers", "-productVersion")
	add("macos", macos, major(macos) == 14 || major(macos) == 15, "Epic documents Sonoma 14.5 to Sequoia 15 for 5.9; newer is untested")
	xcode := toolVersion("xcodebuild", "-version")
	add("xcode", xcode, strings.HasPrefix(xcode, "26.0") || strings.HasPrefix(xcode, "26.1"),
		"Epic recommends 26.1.1 for 5.9 and says 26.4 does not work; newer is undocumented")
	engine, err := enginePath()
	value := ""
	if err == nil {
		value = "found"
		if data, err := os.ReadFile(filepath.Join(engine, "Engine/Build/Build.version")); err == nil {
			value = strings.Join(strings.Fields(string(data)), " ")
		}
	}
	add("unreal", value, err == nil, "Unreal Engine 5.9 is not installed")
	for _, t := range [][]string{{"git-lfs", "version"}, {"clang++", "--version"}, {"python3", "--version"}} {
		v := toolVersion(t[0], t[1])
		add(t[0], v, v != "", "missing")
	}
	add("go", strings.TrimPrefix(runtime.Version(), "go"), true, "")
	mem := commandOutput("sysctl", "-n", "hw.memsize")
	bytesRAM, _ := strconv.ParseUint(mem, 10, 64)
	add("memory_gb", strconv.FormatUint(bytesRAM>>30, 10), bytesRAM>>30 >= 32, "Epic: minimum 16 GB, recommended 32 GB")
	_, err = os.Stat("sjezdue.UPROJECT")
	add("case_insensitive_volume", strconv.FormatBool(err == nil), err == nil, "keep the engine and the project on a case-insensitive APFS volume")
	var fs syscall.Statfs_t
	if err := syscall.Statfs(".", &fs); err != nil {
		return err
	}
	free := fs.Bavail * uint64(fs.Bsize) / 1e9
	add("disk_free_gb", strconv.FormatUint(free, 10), free >= 150, "the plan asks for 150 GB")
	for _, c := range checks {
		mark := "ok  "
		if !c.OK {
			mark = "FAIL"
		}
		fmt.Printf("%s %-23s %s %s\n", mark, c.Name, c.Value, c.Note)
	}
	return writeYAML("docs/verdikt/env.yaml", map[string]any{"checks": checks})
}

package main

import (
	"bytes"
	"encoding/json"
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
	"time"

	"gopkg.in/yaml.v3"
)

const localConfig = "Tools/sjezdue/local.yaml" // not in git: engine: <path>, apple_team: <id>, distribution: <path>

type localSettings struct {
	Engine       string `yaml:"engine"`
	AppleTeam    string `yaml:"apple_team"`
	Distribution string `yaml:"distribution"`
}

func readLocal() (localSettings, error) {
	var c localSettings
	data, err := os.ReadFile(localConfig)
	if errors.Is(err, os.ErrNotExist) {
		return c, nil
	}
	if err == nil {
		err = yaml.Unmarshal(data, &c)
	}
	if err != nil {
		return c, fmt.Errorf("%s: %w", localConfig, err)
	}
	return c, nil
}

// enginePath: SJEZDUE_ENGINE, then local.yaml, then the default launcher location.
func enginePath() (string, error) {
	dir := os.Getenv("SJEZDUE_ENGINE")
	if dir == "" {
		c, err := readLocal()
		if err != nil {
			return "", err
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

// ue wraps the engine command lines of plan ch. 5.4.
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
		return command(filepath.Join(batch, "Mac/Build.sh"), "SjezdUEEditor", "Mac", "Development", "-project="+project,
			"-WaitMutex", "-UBADisableRemote").Run() // one machine: the build accelerator has no reason to listen on the network
	case "bake", "levels":
		commandlet := map[string]string{"bake": "SjezdBake", "levels": "SjezdLevels"}[sub]
		return command(editor+"-Cmd", project, "-run="+commandlet, "-unattended", "-nopause", "-nullrhi", "-stdout").Run()
	case "test":
		return ueTest(editor+"-Cmd", project, filepath.Join(root, "run/ue-test"))
	case "editor":
		return command(editor, project).Run()
	case "run":
		if len(args) == 1 {
			return command(editor, project, "/Game/Maps/"+args[0], "-game", "-windowed", "-ResX=1920", "-ResY=1200").Run()
		}
	case "install":
		if len(args) == 1 {
			return command("xcrun", "devicectl", "device", "install", "app", "--device", args[0], "run/package/IOS/SjezdUE.app").Run()
		}
	case "testflight":
		if len(args) == 0 || len(args) == 1 && args[0] == "--no-upload" {
			return testflight(len(args) == 0)
		}
	case "smoke":
		return ueSmoke()
	case "shots", "bench", "video":
		tier := flag(args, "--tier")
		if tier == "" {
			tier = "Plynula"
		}
		return ueCapture(sub, tier, flag(args, "--only"), editor, project, root)
	case "package":
		platform := map[string]string{"mac": "Mac", "ios": "IOS", "android": "Android"}[flag(args, "--platform")]
		if platform == "IOS" {
			forget, err := signingTeam()
			if err != nil {
				return err
			}
			defer forget()
			if err := writeIcon(); err != nil {
				return err
			}
		}
		if platform != "" {
			uat := []string{"BuildCookRun", "-project=" + project, "-platform=" + platform,
				"-clientconfig=Development", "-build", "-cook", "-stage", "-pak",
				// not -archive: on the Mac it copies an app without its content and libraries
				"-nop4", "-utf8output",
				"-ubtargs=-WaitMutex -UBADisableRemote"}
			if platform == "Android" {
				uat = append(uat, "-package") // puts the content into the apk, but only from the default staging directory
			} else {
				uat = append(uat, "-stagingdirectory="+filepath.Join(root, "run/package"))
			}
			return command(filepath.Join(batch, "RunUAT.sh"), uat...).Run()
		}
	}
	return errors.New("usage: ue build | test | bake | levels | smoke | shots | bench | video [--tier Plynula|Wow] [--only cernastena|kotlina] | editor | run <map> | package --platform mac|ios|android | install <iPhone> | testflight [--no-upload]")
}

// signingTeam lends the team id to the build through an ini file outside git; the Mac app is signed to run locally.
func signingTeam() (func(), error) {
	c, err := readLocal()
	if err != nil {
		return nil, err
	}
	if c.AppleTeam == "" {
		return nil, errors.New("apple_team is missing in " + localConfig)
	}
	const file = "Config/UserEngine.ini"
	text := "[/Script/MacTargetPlatform.XcodeProjectSettings]\nCodeSigningTeam=" + c.AppleTeam + "\n"
	return func() { os.Remove(file) }, os.WriteFile(file, []byte(text), 0o600)
}

// noMCP: unattended runs need no MCP server, and another editor may hold its port.
const noMCP = "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"

// ueTest runs the automation tests and trusts only the report: the editor exits 0 even when it ran nothing.
func ueTest(editor, project, report string) error {
	if err := os.RemoveAll(report); err != nil {
		return err
	}
	cmd := exec.Command(editor, project, "-ExecCmds=Automation RunTests Sjezd; Quit", "-unattended", "-nopause", "-nosplash",
		"-nullrhi", "-stdout", "-FullStdOutLogOutput", "-ReportExportPath="+report,
		noMCP)
	out, runErr := cmd.CombinedOutput()
	if err := os.WriteFile("run/ue-test.log", out, 0o644); err != nil {
		return err
	}
	data, err := os.ReadFile(filepath.Join(report, "index.json"))
	if err != nil {
		return fmt.Errorf("no test report, see run/ue-test.log: %w", errors.Join(err, runErr))
	}
	var r struct {
		Succeeded             int
		SucceededWithWarnings int
		Failed                int
		NotRun                int
	}
	if err := json.Unmarshal(bytes.TrimPrefix(data, []byte("\xef\xbb\xbf")), &r); err != nil {
		return err
	}
	passed := r.Succeeded + r.SucceededWithWarnings
	fmt.Printf("ue test: %d passed, %d failed, %d not run\n", passed, r.Failed, r.NotRun)
	if passed == 0 || r.Failed+r.NotRun > 0 {
		return errors.New("engine tests failed, see run/ue-test.log")
	}
	return compareHashes(out)
}

// ueCapture runs the game unattended: comparison shots, a ride of all disciplines by key presses with frame times,
// or a short video. The game quits by itself.
func ueCapture(kind, tier, only, editor, project, root string) error {
	targets := map[string]string{
		"shots": filepath.Join(root, "docs/shots/ue", tier),
		"bench": filepath.Join(root, "run/bench-"+tier+".json"),
		"video": filepath.Join(root, "run/video-"+tier),
	}
	target := targets[kind]
	size := []string{"-ResX=1920", "-ResY=1200"}
	if kind == "video" {
		size = []string{"-ResX=1280", "-ResY=800"}
	}
	if only != "" { // a quick look at one track, not the set for the repo
		target = map[string]string{"shots": filepath.Join(root, "run/look", tier), "bench": filepath.Join(root, "run/bench-"+tier+"-"+only+".json"),
			"video": filepath.Join(root, "run/look/video-"+tier)}[kind]
	}
	if err := os.RemoveAll(target); err != nil {
		return err
	}
	name := map[string]string{"shots": "Shots", "bench": "Bench", "video": "Video"}[kind]
	// ForceRes: a window larger than the desktop in points silently became 1280x720
	args := append([]string{project, "/Game/Maps/Hory", "-game", "-windowed", "-ForceRes", "-unattended", "-nosplash", "-stdout", "-FullStdOutLogOutput",
		"-SjezdTier=" + tier, noMCP, "-Sjezd" + name + "=" + target}, size...)
	if only != "" {
		args = append(args, "-SjezdOnly="+only)
	}
	out, runErr := exec.Command(editor, args...).CombinedOutput()
	logFile := "run/ue-" + kind + "-" + tier + ".log" // both tiers may run at once
	if err := os.WriteFile(logFile, out, 0o644); err != nil {
		return err
	}
	if bad := bytes.Count(out, []byte(": Error: ")); bad > 0 || runErr != nil {
		return fmt.Errorf("%d error lines, see %s: %v", bad, logFile, runErr)
	}
	switch kind {
	case "bench":
		data, err := os.ReadFile(target)
		if err != nil {
			return err
		}
		fmt.Print(string(data))
	case "video":
		return command("ffmpeg", "-y", "-loglevel", "error", "-framerate", "30", "-i", filepath.Join(target, "%05d.png"),
			"-f", "s16le", "-ar", "48000", "-ac", "2", "-i", filepath.Join(target, "sound.pcm"), "-c:a", "aac", "-b:a", "160k",
			"-c:v", "libx264", "-crf", "23", "-pix_fmt", "yuv420p", target+".mp4").Run()
	case "shots":
		shots, err := filepath.Glob(filepath.Join(target, "*.png"))
		if err != nil {
			return err
		}
		fmt.Printf("ue shots: %d images\n", len(shots))
		if only == "" && len(shots) != 16 {
			return errors.New("16 images expected, see " + logFile)
		}
		if only == "kotlina" { // the targets are about snow on the piste
			return nil
		}
		return measureShots(target, filepath.Join(root, "run/shots-measure", tier))
	}
	return nil
}

// ueSmoke starts the packaged Mac app, lets it run for a while and fails when it dies or logs an error.
func ueSmoke() error {
	out, err := os.Create("run/ue-smoke.log")
	if err != nil {
		return err
	}
	defer out.Close()
	app := exec.Command("run/package/Mac/SjezdUE.app/Contents/MacOS/SjezdUE", "-windowed", "-ResX=1280", "-ResY=800", "-stdout", "-FullStdOutLogOutput")
	app.Stdout, app.Stderr = out, out
	if err := app.Start(); err != nil {
		return err
	}
	exited := make(chan error, 1)
	go func() { exited <- app.Wait() }()
	select {
	case err := <-exited:
		return fmt.Errorf("the app quit on its own, see run/ue-smoke.log: %v", err)
	case <-time.After(20 * time.Second):
	}
	if err := app.Process.Signal(syscall.SIGTERM); err != nil {
		return err
	}
	<-exited
	log, err := os.ReadFile("run/ue-smoke.log")
	if err != nil {
		return err
	}
	if !bytes.Contains(log, []byte("Bringing World /Game/Maps/")) {
		return errors.New("no map was loaded, see run/ue-smoke.log")
	}
	if bad := bytes.Count(log, []byte(": Error: ")); bad > 0 {
		return fmt.Errorf("%d error lines, see run/ue-smoke.log", bad)
	}
	fmt.Println("ue smoke: the packaged app runs and loads its map")
	return nil
}

var hashLine = regexp.MustCompile(`SjezdHash (\S+) ([0-9a-f]{16})`)

// compareHashes reports whether the engine build of the core gives the same bits as simcli. A difference is not
// an error: the tolerances decide (plan ch. 8).
func compareHashes(log []byte) error {
	want, err := exec.Command("./"+simcli, "--hash").Output()
	if err != nil {
		return err
	}
	have := map[string]string{}
	for _, m := range hashLine.FindAllSubmatch(log, -1) {
		have[string(m[1])] = string(m[2])
	}
	same, all := 0, strings.Fields(string(want))
	for i := 0; i+1 < len(all); i += 2 {
		if have[all[i]] == all[i+1] {
			same++
		} else {
			fmt.Printf("fingerprint differs: %s\n", all[i])
		}
	}
	fmt.Printf("ue test: %d/%d runs bit-identical with simcli\n", same, len(all)/2)
	return nil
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
	add("xcode", xcode, strings.HasPrefix(xcode, "26.0") || strings.HasPrefix(xcode, "26.1") || major(xcode) == 27,
		"Epic recommends 26.1.1 for 5.9 and says 26.4 does not work; 27.3 is verified here")
	metal := toolVersion("xcrun", "metal", "--version")
	add("metal_toolchain", metal, metal != "", "run: xcodebuild -downloadComponent MetalToolchain")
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

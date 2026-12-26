package main

import (
	"bufio"
	"bytes"
	"errors"
	"fmt"
	"image"
	"image/color"
	"image/png"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"time"
)

const (
	bundleID   = "com.ol1n.sjezdue"
	iosApp     = "run/package/IOS/SjezdUE.app"
	iconSource = "docs/shots/ue/Wow/cernastena_300.png"
	iconDir    = "Build/IOS/Resources/Assets.xcassets/AppIcon.appiconset" // the engine prefers it to its own icon
)

// writeIcon cuts the middle of a game shot into the sizes of the iOS icon.
func writeIcon() error {
	f, err := os.Open(iconSource)
	if err != nil {
		return err
	}
	defer f.Close()
	shot, err := png.Decode(f)
	if err != nil {
		return fmt.Errorf("%s: %w", iconSource, err)
	}
	if err := os.MkdirAll(iconDir, 0o755); err != nil {
		return err
	}
	var entries []string
	for _, i := range []struct {
		pixels             int
		size, idiom, scale string
	}{{120, "60x60", "iphone", "2x"}, {152, "76x76", "ipad", "2x"}, {167, "83.5x83.5", "ipad", "2x"}, {1024, "1024x1024", "ios-marketing", "1x"}} {
		name := fmt.Sprintf("Icon%d.png", i.pixels)
		var out bytes.Buffer
		if err := png.Encode(&out, squareIcon(shot, i.pixels)); err != nil {
			return err
		}
		if err := os.WriteFile(filepath.Join(iconDir, name), out.Bytes(), 0o644); err != nil {
			return err
		}
		entries = append(entries, fmt.Sprintf(`{"size":%q,"idiom":%q,"filename":%q,"scale":%q}`, i.size, i.idiom, name, i.scale))
	}
	contents := `{"images":[` + strings.Join(entries, ",") + `],"info":{"version":1,"author":"xcode"}}` + "\n"
	return os.WriteFile(filepath.Join(iconDir, "Contents.json"), []byte(contents), 0o644)
}

// squareIcon scales the central square by averaging samples. The result is opaque, the store refuses an alpha channel.
func squareIcon(src image.Image, size int) image.Image {
	b := src.Bounds()
	side := min(b.Dx(), b.Dy())
	left, top := b.Min.X+(b.Dx()-side)/2, b.Min.Y+(b.Dy()-side)/2
	const n = 8 // samples per pixel and axis
	dst := image.NewRGBA(image.Rect(0, 0, size, size))
	for y := range size {
		for x := range size {
			var r, g, bl uint32
			for s := range n * n {
				cr, cg, cb, _ := src.At(left+(x*n+s%n)*side/(size*n), top+(y*n+s/n)*side/(size*n)).RGBA()
				r, g, bl = r+cr>>8, g+cg>>8, bl+cb>>8
			}
			dst.SetRGBA(x, y, color.RGBA{uint8(r / (n * n)), uint8(g / (n * n)), uint8(bl / (n * n)), 255})
		}
	}
	return dst
}

// testflight signs the packaged app for the store and uploads it: the steps of the Distribution pipeline, run here
// because its hosted machines have no Unreal Engine. The keys and the profile stay in the Distribution checkout.
func testflight(upload bool) error {
	c, err := readLocal()
	if err != nil {
		return err
	}
	if c.AppleTeam == "" || c.Distribution == "" {
		return errors.New("apple_team or distribution (path of the Distribution checkout) is missing in " + localConfig)
	}
	profile, err := os.ReadFile(filepath.Join(c.Distribution, "Apple/SjezdUE/SjezdUE_AppStore.mobileprovision"))
	if err != nil {
		return fmt.Errorf("run `distctl provision sjezdue --apply` first: %w", err)
	}
	forget, uuid, err := installProfile(profile)
	if err != nil {
		return err
	}
	defer forget()

	const dir = "run/testflight"
	if err := os.RemoveAll(dir); err != nil {
		return err
	}
	archive := filepath.Join(dir, "SjezdUE.xcarchive")
	if err := os.MkdirAll(filepath.Join(archive, "Products/Applications"), 0o755); err != nil {
		return err
	}
	if err := command("ditto", iosApp, filepath.Join(archive, "Products/Applications/SjezdUE.app")).Run(); err != nil {
		return err
	}
	version, err := plistValue(filepath.Join(iosApp, "Info.plist"), "CFBundleShortVersionString")
	if err != nil {
		return err
	}
	build, err := plistValue(filepath.Join(iosApp, "Info.plist"), "CFBundleVersion")
	if err != nil {
		return err
	}
	if err := writePlist(filepath.Join(archive, "Info.plist"), `<key>ApplicationProperties</key><dict>
<key>ApplicationPath</key><string>Applications/SjezdUE.app</string>
<key>CFBundleIdentifier</key><string>`+bundleID+`</string>
<key>CFBundleShortVersionString</key><string>`+version+`</string>
<key>CFBundleVersion</key><string>`+build+`</string>
<key>SigningIdentity</key><string>Apple Development</string>
<key>Team</key><string>`+c.AppleTeam+`</string></dict>
<key>ArchiveVersion</key><integer>2</integer>
<key>CreationDate</key><date>`+time.Now().UTC().Format("2006-01-02T15:04:05Z")+`</date>
<key>Name</key><string>SjezdUE</string>
<key>SchemeName</key><string>SjezdUE</string>`); err != nil {
		return err
	}
	options := filepath.Join(dir, "ExportOptions.plist")
	if err := writePlist(options, `<key>method</key><string>app-store-connect</string>
<key>destination</key><string>export</string>
<key>signingStyle</key><string>manual</string>
<key>signingCertificate</key><string>Apple Distribution</string>
<key>teamID</key><string>`+c.AppleTeam+`</string>
<key>manageAppVersionAndBuildNumber</key><false/>
<key>uploadSymbols</key><false/>
<key>provisioningProfiles</key><dict><key>`+bundleID+`</key><string>`+uuid+`</string></dict>`); err != nil {
		return err
	}
	if err := command("xcodebuild", "-exportArchive", "-archivePath", archive, "-exportOptionsPlist", options, "-exportPath", dir).Run(); err != nil {
		return err
	}
	fmt.Printf("SjezdUE %s (%s) signed for the store\n", version, build)
	if !upload {
		return nil
	}
	keys := filepath.Join(c.Distribution, "Apple/_Keys")
	key, issuer, err := storeKey(filepath.Join(keys, "distctl.env"))
	if err != nil {
		return err
	}
	cmd := command("xcrun", "altool", "--upload-app", "--type", "ios", "--file", filepath.Join(dir, "SjezdUE.ipa"), "--apiKey", key, "--apiIssuer", issuer)
	cmd.Env = append(os.Environ(), "API_PRIVATE_KEYS_DIR="+keys)
	return cmd.Run()
}

// installProfile puts the profile where Xcode looks for it; the returned function removes it unless it was there before.
func installProfile(profile []byte) (func(), string, error) {
	cmd := exec.Command("security", "cms", "-D")
	cmd.Stdin = bytes.NewReader(profile)
	plist, err := cmd.Output()
	if err != nil {
		return nil, "", fmt.Errorf("reading the provisioning profile: %w", err)
	}
	cmd = exec.Command("plutil", "-extract", "UUID", "raw", "-")
	cmd.Stdin = bytes.NewReader(plist)
	out, err := cmd.Output()
	if err != nil {
		return nil, "", fmt.Errorf("profile without UUID: %w", err)
	}
	uuid := strings.TrimSpace(string(out))
	home, err := os.UserHomeDir()
	if err != nil {
		return nil, "", err
	}
	dir := filepath.Join(home, "Library/MobileDevice/Provisioning Profiles")
	file := filepath.Join(dir, uuid+".mobileprovision")
	if _, err := os.Stat(file); err == nil {
		return func() {}, uuid, nil
	}
	if err := os.MkdirAll(dir, 0o755); err != nil {
		return nil, "", err
	}
	return func() { os.Remove(file) }, uuid, os.WriteFile(file, profile, 0o644)
}

func plistValue(file, key string) (string, error) {
	out, err := exec.Command("plutil", "-extract", key, "raw", file).Output()
	if err != nil {
		return "", fmt.Errorf("%s has no %s, run `ue package --platform ios` first: %w", file, key, err)
	}
	return strings.TrimSpace(string(out)), nil
}

func writePlist(file, dict string) error {
	text := `<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>` + dict + "</dict></plist>\n"
	return os.WriteFile(file, []byte(text), 0o600)
}

// storeKey reads the App Store Connect key id and issuer that distctl uses on this machine.
func storeKey(file string) (key, issuer string, err error) {
	data, err := os.ReadFile(file)
	if err != nil {
		return "", "", err
	}
	for s := bufio.NewScanner(bytes.NewReader(data)); s.Scan(); {
		k, v, _ := strings.Cut(strings.TrimSpace(s.Text()), "=")
		switch v = strings.Trim(strings.TrimSpace(v), `"`); strings.TrimSpace(k) {
		case "DISTCTL_ASC_KEY_ID":
			key = v
		case "DISTCTL_ASC_ISSUER":
			issuer = v
		}
	}
	if key == "" || issuer == "" {
		return "", "", errors.New("DISTCTL_ASC_KEY_ID or DISTCTL_ASC_ISSUER is missing in the Distribution checkout")
	}
	return key, issuer, nil
}

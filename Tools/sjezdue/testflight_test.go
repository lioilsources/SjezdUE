package main

import (
	"image"
	"image/color"
	"os"
	"path/filepath"
	"testing"
)

func TestSquareIcon(t *testing.T) {
	src := image.NewRGBA(image.Rect(0, 0, 40, 20)) // the sides are red, the central square is blue
	for y := range 20 {
		for x := range 40 {
			c := color.RGBA{255, 0, 0, 255}
			if x >= 10 && x < 30 {
				c = color.RGBA{0, 0, 255, 255}
			}
			src.SetRGBA(x, y, c)
		}
	}
	for _, size := range []int{7, 64} {
		icon := squareIcon(src, size)
		for _, p := range []int{0, size / 2, size - 1} {
			if got := icon.At(p, p); got != (color.RGBA{0, 0, 255, 255}) {
				t.Errorf("size %d, pixel %d: %v", size, p, got)
			}
		}
	}
}

func TestStoreKey(t *testing.T) {
	file := filepath.Join(t.TempDir(), "distctl.env")
	if err := os.WriteFile(file, []byte("# note\nDISTCTL_ASC_KEY_ID=abc\nDISTCTL_ASC_ISSUER=\"def\"\n"), 0o600); err != nil {
		t.Fatal(err)
	}
	if key, issuer, err := storeKey(file); err != nil || key != "abc" || issuer != "def" {
		t.Errorf("got %q %q %v", key, issuer, err)
	}
	if err := os.WriteFile(file, []byte("DISTCTL_ASC_KEY_ID=abc\n"), 0o600); err != nil {
		t.Fatal(err)
	}
	if _, _, err := storeKey(file); err == nil {
		t.Error("a missing issuer must be an error")
	}
}

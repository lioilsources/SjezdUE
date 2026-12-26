package main

import (
	"errors"
	"fmt"
	"image"
	_ "image/png"
	"os"
	"path/filepath"
	"slices"
	"strings"
)

// snowLight holds what plan ch. 11.2 asks for, brightness in percent of the display range.
type snowLight struct {
	Sun, Shade   float64 // median brightness of snow in the sun and in the shade
	Burnt        float64 // share of burnt-out pixels in the picture
	Blue         bool    // most of the shade has more blue than red
	SunN, ShadeN int
}

func luma(img image.Image, x, y int) (r, g, b, l float64) {
	r16, g16, b16, _ := img.At(x, y).RGBA()
	r, g, b = float64(r16)/65535, float64(g16)/65535, float64(b16)/65535
	return r, g, b, 0.2126*r + 0.7152*g + 0.0722*b
}

// analyseSnow tells sun from shade by comparing the picture with the same one without shadows.
func analyseSnow(shot, mask, noShadow image.Image) snowLight {
	var sun, shade []float64
	blue := 0
	burnt, all := 0, 0
	b := shot.Bounds()
	for y := b.Min.Y; y < b.Max.Y; y += 2 {
		for x := b.Min.X; x < b.Max.X; x += 2 {
			r, g, bl, l := luma(shot, x, y)
			all++
			if min(r, g, bl) > 0.996 {
				burnt++
			}
			mr, mg, mb, _ := luma(mask, x, y)
			if mg < 0.4 || mr > 0.45*mg || mb > 0.6*mg {
				continue // not snow, a net in front of it, or too far in the haze
			}
			_, _, _, open := luma(noShadow, x, y)
			switch {
			case open-l > 0.15:
				shade = append(shade, l)
				if bl > r {
					blue++
				}
			case open-l < 0.02:
				sun = append(sun, l)
			}
		}
	}
	median := func(v []float64) float64 {
		if len(v) == 0 {
			return 0
		}
		slices.Sort(v)
		return 100 * v[len(v)/2]
	}
	return snowLight{median(sun), median(shade), 100 * float64(burnt) / float64(all), 2*blue > len(shade), len(sun), len(shade)}
}

func readImage(name string) (image.Image, error) {
	f, err := os.Open(name)
	if err != nil {
		return nil, err
	}
	defer f.Close()
	img, _, err := image.Decode(f)
	return img, err
}

// measureShots checks the brightness targets over all shots of the piste.
func measureShots(dir, measure string) error {
	masks, err := filepath.Glob(filepath.Join(measure, "*.mask.png"))
	if err != nil || len(masks) == 0 {
		return errors.Join(err, errors.New("no mask pictures to measure"))
	}
	var suns, shades []float64
	worstBurnt, blue := 0.0, true
	for _, m := range masks {
		name := strings.TrimSuffix(filepath.Base(m), ".mask.png")
		var img [3]image.Image
		for i, f := range []string{filepath.Join(dir, name+".png"), m, filepath.Join(measure, name+".noshadow.png")} {
			if img[i], err = readImage(f); err != nil {
				return err
			}
		}
		l := analyseSnow(img[0], img[1], img[2])
		fmt.Printf("%-18s sun %5.1f %% (%d px)  shade %5.1f %% (%d px)  burnt %.2f %%\n", name, l.Sun, l.SunN, l.Shade, l.ShadeN, l.Burnt)
		if l.SunN > 2000 {
			suns = append(suns, l.Sun)
		}
		if l.ShadeN > 2000 {
			shades = append(shades, l.Shade)
			blue = blue && l.Blue
		}
		worstBurnt = max(worstBurnt, l.Burnt)
	}
	mean := func(v []float64) float64 {
		s := 0.0
		for _, x := range v {
			s += x
		}
		return s / float64(max(1, len(v)))
	}
	sun, shade := mean(suns), mean(shades)
	fmt.Printf("snow: sun %.1f %% (85-95), shade %.1f %% (25-40), shade blue %t, burnt at most %.2f %% (1)\n", sun, shade, blue, worstBurnt)
	if sun < 85 || sun > 95 || shade < 25 || shade > 40 || !blue || worstBurnt > 1 {
		return errors.New("brightness targets of plan ch. 11.2 not met")
	}
	return nil
}

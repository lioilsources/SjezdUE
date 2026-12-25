package main

import "testing"

func TestCompareRunCatchesDeviations(t *testing.T) {
	str := func(s string) *string { return &s }
	base := goldenRun{Crash: str("naraz s=564 vw=3.8"), Time: 32.871, Splits: []float64{18.76}, Vmax: 93.4, Gmax: 2.55}
	if errs := compareRun(base, base); len(errs) != 0 {
		t.Fatalf("identical runs differ: %v", errs)
	}
	for name, change := range map[string]func(*goldenRun){
		"time":        func(r *goldenRun) { r.Time += 0.03 },
		"split":       func(r *goldenRun) { r.Splits = []float64{18.79} },
		"split count": func(r *goldenRun) { r.Splits = nil },
		"vmax":        func(r *goldenRun) { r.Vmax += 0.4 },
		"gmax":        func(r *goldenRun) { r.Gmax += 0.04 },
		"finished":    func(r *goldenRun) { r.Finished = true },
		"crash place": func(r *goldenRun) { r.Crash = str("naraz s=570 vw=3.8") },
		"crash kind":  func(r *goldenRun) { r.Crash = str("naraz vnitrni s=564 vw=3.8") },
		"no crash":    func(r *goldenRun) { r.Crash = nil },
	} {
		r := base
		change(&r)
		if len(compareRun(r, base)) == 0 {
			t.Errorf("%s: deviation not caught", name)
		}
	}
	near := base
	near.Time, near.Crash = base.Time+0.015, str("naraz s=567 vw=3.7")
	if errs := compareRun(near, base); len(errs) != 0 {
		t.Errorf("within tolerance but reported: %v", errs)
	}
}

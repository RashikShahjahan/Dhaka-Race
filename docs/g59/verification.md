# G59 technical checks

These checks establish that the materials work. They supply no player responses.

## Matched clips

The playable references are the [G47 instrumented G35 rebuild](../g47/g35-rebuild.json) at `902f86b1df0c90e0625c412a929073630c6f1226` and the [final G58 package](../g58/builds.json) at `06f0eb2ff49e1c1f3a10d54869105f36f612429b`. Each [capture build](builds.json) retains its own city's archive and all five cooked containers. G35 and G58 have different archives. This compares whole versions and cannot isolate an individual treatment.

- At about 2.54 GiB free, used separate output folders in `Unreal/Saved/G59`, APFS stage clones, stripped links, free-space checks and per-clip streaming. The G35 intermediate build tree was unavailable. Its retained source differed from G35 in the three profiler files. Recompiled the 48 G35 game sources with the available Mac Development build settings and shared engine objects. G58 reused its objects except for the camera file. Both capture applications passed strict signature checks. No gameplay sources, editor package, existing stages, comparison assets, saves or caches were replaced.
- [Capture preparation](../../Unreal/capture-g59.py) writes temporary camera sources to separate folders. It uses the G46 mask for the print atlas and sign bands, suppresses destination boards and omits the wholesale pilot override. Neither build enables regional studies. Rendered a moving 3D camera with the gallery clock and traffic held still. These are silent inspection clips, not live gameplay or timings.
- M4, 1440 × 900, 75% scene scale, minute 480, dry. Both first capture launches completed. All 976 paired samples agreed at logged precision on sample order, eye, forward, up, FOV, minute, rain and traffic count. Sample 30 matches the three historical G47 lenses on P11–P13. Compare [pair records](pairs.csv) and [G47 camera records](../g47/g35-g47-cameras.csv). Submitted people can differ, including 112 versus 111 at Indira Road. Matching the lens does not imply identical people or scene pixels.
- Each shot settles for 24 frames before 61 samples. Encoded with FFmpeg to silent H.264 at 1120 × 700, 20 fps. Inspected beginning, middle and end across both versions. No visible HUD or identifying lettering found in the sampled frames. Checked P04 and P09 at five-frame intervals, then retained the same first 36 samples on both builds at 12 fps to avoid a head filling the lens and a wall closing the sightline. The wall still narrows P09. Retained all full clips locally. The shipped 926 samples per build have matching camera traces. The digest covers the logged G59 fields after the prefix, one LF-terminated row per retained frame.
- The browser shuffles pairs, independently flips each build order and separates repeat views by at least nine positions. The shuffled pilot follows the clips. A participant sees one randomly assigned profile/weather combination across all seven sets. The player bundle excludes district names, build mapping, scoring notes, observers and routes.

## Checks and reproduction

From `Unreal` run the following. Omit `--logs` away from the capture machine. The ZIP target must be new. The browser check needs Playwright and Chromium with H.264 support. Set `CHROME_BIN` to an installed compatible executable if needed.

```sh
python3 -B check-g59.py --logs Saved/G59/35/first/run.log Saved/G59/58/first/run.log --bundle Saved/G59/street-review.zip
node ../docs/g59/check.cjs
python3 -B -m unittest discover -s Tests -p 'test_*.py'
```

The media check decoded and counted every frame of all 32 files. The offline ZIP passed CRC and file-count checks, with 32 movies, 64 pilot images and four web files. Chrome for Testing played each MP4 through the end at accelerated speed, checked narrow and desktop layouts, the question order, randomisation, Bangla partial save and resume, and all 39 final responses. The [original G46 page](../g46/review.html) loaded all 64 views and exported 28 set/condition rows. The observer form exported all three leg layouts and distinguished unknown counts from zero. Test downloads were discarded.

The route helper uses the G58 native game objects. To relink it on this machine from `Unreal` with the existing 36 objects and a fresh output path if needed, use the following commands. For a fresh checkout build the game sources listed by [the native test script](../../Unreal/test-native.sh) with `Tests/ReviewStart.cpp`. The launcher accepts `G35_STAGE` and `G58_STAGE` pointing to the original signed stages and verifies their hashes. Use the [observer guide](routes.md) to run actual sessions.

```sh
mkdir -p Saved/G59/native
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -Werror -ISource/DhakaLife Saved/G58/native/obj/*.o Tests/ReviewStart.cpp -lz -o Saved/G59/native/ReviewStart
python3 -B review-g59.py 58 turn rain M4 --check
```

All 88 Python tests passed. Native Banasree passed, including the G46 dry and wet Johnson round trips on both shoulders (153–154 m). The space guard stopped the chained run before Day. Day then passed separately using existing objects and its own saves, with dry and wet reloads at Tk 862 and Tk 957. The start helper wrote and reloaded 32 isolated starts (28 current, four baseline). Both original packages passed identity and signature checks. Timed exits without movement input checked all eight core build/route/weather launches. The first check stopped after the second launch because it expected an entire game minute outdoors. The fraction had advanced by 0.292. A fresh eight-launch pass verified positive fractional or whole time advances and unchanged start positions on exit. No person drove or navigated in those checks.

## Open performance history

There is no new performance claim. [G58](../g58/README.md#road-5-performance) passed 15 of 18 budget runs. High driving p95 missed on first sunset (61.91 ms), repeat daylight (54.09) and repeat night (50.89). All 16 standard route and drive p95 readings worsened against recorded G57. There were 227 standard and 40 loaded stalls above 50 ms. Loaded rain reached 60.13 ms at the exit, 208.37 at handoff and 273.08 on the repeat drive. The separate loaded profile exceeded both p95 limits, and fresh unprofiled rain included 402.06 ms. Keep the older high-memory misses and G55/G57 drive spikes open. Neither the capture timings nor the launch checks replace those results.

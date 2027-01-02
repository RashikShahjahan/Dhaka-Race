"""Prepare two capture-only DhakaMode copies. Run from Unreal with the G47
instrumented G35 tree and G58 tree. Never install these over a playable build.
"""
import argparse
from pathlib import Path
import re

VIEWS = (
    'Khilgaon approach', 'Wari approach', 'Shewrapara approach', 'Adabar approach',
    'Indira Road approach', 'Niketan approach', 'Paltan return', 'Azampur approach',
    'Postogola approach', 'Beraid approach', 'Into the lane', 'Mirpur junction',
    'Aftabnagar open', 'Dhanmondi wall', 'Karwan Bazar bay', 'Sadarghat opening',
)

# Keep the G47 street clock and traffic fixed. Ease through the reference
# camera at the middle sample. The motion is rendered in the game world.
SHOT = r"""
            if (StreetPass == 46)
            {
                std::erase_if(Game.scene.draws, [](const Dhaka::Draw& D) { return D.Id <= -100; });
                const int32 Sample = (SmokeFrame - 1) % ViewFrames - 24;
                const float T = FMath::Clamp((Sample - 30) / 30.f, -1.f, 1.f);
                const float Motion = T * (1.5f - .5f * T * T);
                Game.scene.view(Dhaka::at(View.Target(), View.Height),
                                Game.avatar.yaw + 6.f * Motion, View.Pitch,
                                View.Size * (1.f - .075f * Motion), false);
                if (Sample >= 0)
                {
                    const auto& Lens = Game.scene.camera;
                    UE_LOG(LogTemp, Display, TEXT("G59 %d %d %d %.3f %d %.5f %.5f %.5f %.5f %.5f %.5f %.6f %.6f %.6f %.6f"),
                        ViewIndex, Sample, Game.sim.clock, Game.sim.weather.rain, int32(Game.transport.traffic.size()),
                        Lens.Position.X, Lens.Position.Y, Lens.Position.Z, Lens.Forward.X, Lens.Forward.Y, Lens.Forward.Z,
                        Lens.Up.X, Lens.Up.Y, Lens.Up.Z, Lens.Fov);
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("G59-%02d-%02d.png"), ViewIndex, Sample), false, false);
                }
            }
"""


def prepare(old, current, output):
    files = {tag: (root / 'Source/DhakaLife/DhakaMode.cpp').read_text()
             for tag, root in [('35', old), ('58', current)]}
    table = r'(static constexpr FStreetView PilotViews\[\] = \{\n)(.*?)(\n\};)'
    rows = []
    for name in VIEWS:
        source = files['58'] if name not in VIEWS[10:13] else files['35']
        row, = (line for line in source.splitlines() if '{TEXT("' + name + '"),' in line)
        rows.append(row.rstrip(',') + ',')
    for tag, code in files.items():
        code, count = re.subn(table, r'\1' + '\n'.join(rows) + r'\3', code, flags=re.S)
        assert count == 1
        code = code.replace('ViewFrames = StreetPass == 32', 'ViewFrames = StreetPass == 46 ? 85 : StreetPass == 32')
        code = code.replace('(Index == 8 || Index == 9) ? 805 : 480', '480')
        code = re.sub(r' +else if \(StreetPass == 46 && \(Index == 8 \|\| Index == 9\).*?\n +Game.sim.clock = 805;[^\n]*\n', '', code)
        # G35 reads the small LifeMinutes table before overriding its clock.
        code = code.replace('Game.sim.clock = StreetPass == 32 ?', 'Game.sim.clock = StreetPass == 46 ? 480 : StreetPass == 32 ?')
        marker = '            const int32 TakeFrame = SmokeFrame - ViewIndex * ViewFrames - CrowdWarmup;'
        assert code.count(marker) == 1 and 'StreetPass == 46 ? 85' in code
        code = code.replace(marker, SHOT + marker)
        folder = output / tag
        folder.mkdir(parents=True, exist_ok=True)
        with (folder / 'DhakaMode.cpp').open('x') as f:
            f.write(code)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('g35', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    prepare(args.g35, Path(__file__).resolve().parent, args.output)

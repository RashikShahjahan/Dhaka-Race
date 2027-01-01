// Regenerate with swift Tools/shopfronts.swift from the repository root.
// AppKit shapes the Bangla before baking. The game needs no system fonts.
import AppKit

let source = URL(fileURLWithPath: "Unreal/Data/Art/Trades.json")
let trades = try JSONDecoder().decode([[String]].self, from: Data(contentsOf: source))
precondition(trades.count == 32)
let copy: [(String, String, Int)] = [
    ("গরম চা", "দুধ চা  •  লাল চা", 0x943421),
    ("তাজা ফল", "দেশি ফলের বাজার", 0x246148),
    ("মিষ্টি দই", "খাঁটি দুধের তৈরি", 0xad4528),
    ("শরবত", "ঠান্ডা লেবুর শরবত", 0x27687a),
    ("রঙের মেলা", "ঘর সাজান নতুন রঙে", 0xad3431),
    ("সেরা সিমেন্ট", "মজবুত গাঁথুনি", 0x344c77),
    ("তাঁতের শাড়ি", "নতুন সংগ্রহ", 0x8e3651),
    ("কাগজ ও কলম", "স্কুলের খাতা", 0x31695b),
    ("বইমেলা", "সবার জন্য বই", 0x9c3e2d),
    ("নাট্য উৎসব", "সন্ধ্যা সাতটা", 0x245363),
    ("বৈশাখী মেলা", "গান  •  নাচ  •  মেলা", 0xac5029),
    ("ভর্তি চলছে", "সকাল ও বিকাল", 0x3c4e77),
    ("চা বিস্কুট", "সকাল থেকে রাত", 0x14604c),
    ("চানাচুর", "ঝাল  •  মিষ্টি", 0x993624),
    ("পান সুপারি", "মিষ্টি পান", 0x155a47),
    ("বিশুদ্ধ পানি", "তৃষ্ণা মেটায়", 0x21567e),
    // Left and right displays in the seven retail shells, then two bills.
    ("তেহারি", "কাচ্চি বিরিয়ানি", 0x873724),
    ("দুধ চা", "গরম সিঙাড়া", 0x125448),
    ("বাসের টিকিট", "ঢাকা • সিলেট", 0x224977),
    ("চাল ডাল", "খুচরা ও পাইকারি", 0x942d38),
    ("সোনার গয়না", "কানপাশা ও ঘড়ি", 0x702d41),
    ("ফিরনি", "নাড়ু ও বাকরখানি", 0x175b67),
    ("শাড়ি", "দেশি তাঁতের শাড়ি", 0x194c45),
    ("চুল কাটা", "দাড়ি কামানো", 0x923732),
    ("দুধ চা", "সকাল থেকে রাত", 0x15574c),
    ("সিঙাড়া", "চা ও পরোটা", 0x893227),
    ("গোলাপ", "লাল ও গোলাপি", 0x892957),
    ("লিলি", "ফুলের তোড়া", 0x216341),
    ("চাল", "খুচরা ও পাইকারি", 0x304075),
    ("দুধ", "বিস্কুট ও পানি", 0x165773),
    ("বাসা ভাড়া", "দুই কক্ষ", 0x953136),
    ("রক্ত দিন", "জীবন বাঁচান", 0x8d253b)
] + trades.map { ($0[1], $0[2], Int($0[3], radix: 16)!) }
let atlas = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: 2048, pixelsHigh: 3072,
    bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
    colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: atlas)
func ink(_ hex: Int) -> NSColor {
    return NSColor(deviceRed: CGFloat(hex >> 16)/255, green: CGFloat((hex >> 8)&255)/255,
                   blue: CGFloat(hex&255)/255, alpha: 1)
}
func lettering(_ words: String, _ size: CGFloat, _ y: CGFloat, _ color: Int, _ shift: CGFloat = 0) {
    let s = words as NSString
    let font = NSFont(name: "KohinoorBangla-Semibold", size: size)!
    let attrs: [NSAttributedString.Key: Any] = [.font: font, .foregroundColor: ink(color)]
    // Check shaped runs, including fallback fonts and conjuncts. A
    // nonzero glyph ID cannot by itself certify spelling or placement.
    let line = CTLineCreateWithAttributedString(NSAttributedString(string: words, attributes: attrs))
    precondition(CTLineGetGlyphCount(line) > 0, words)
    for run in CTLineGetGlyphRuns(line) as! [CTRun] {
        var glyphs = [CGGlyph](repeating: 0, count: CTRunGetGlyphCount(run))
        CTRunGetGlyphs(run, CFRange(location: 0, length: 0), &glyphs)
        precondition(!glyphs.contains(0), "Missing glyph in \(words)")
    }
    let bounds = s.size(withAttributes: attrs)
    NSGraphicsContext.saveGraphicsState()
    let t = NSAffineTransform()
    t.translateX(by: 256 + shift, yBy: y - shift)
    t.rotate(byDegrees: size > 50 ? 1.6 : 0)
    t.scaleX(by: min(1.34, (size > 50 ? 453 : 372) / bounds.width), yBy: 1)
    t.concat()
    s.draw(at: NSPoint(x: -bounds.width/2, y: -bounds.height/2), withAttributes: attrs)
    NSGraphicsContext.restoreGraphicsState()
}
for (i, entry) in copy.enumerated() {
    NSGraphicsContext.saveGraphicsState()
    let t = NSAffineTransform()
    t.translateX(by: CGFloat(i%4*512), yBy: CGFloat(i/4*192))
    t.concat()
    NSRect(x: 0, y: 0, width: 512, height: 192).clip()
    let paper = (8...11).contains(i) || (30...31).contains(i)
    let cream = i % 2 == 0 ? 0xffdb78 : 0xffefc2
    // Enamel, sun-faded paint and bright two-colour signboards.
    let enamel = [36, 37, 40, 49, 56, 58].contains(i)
    let band = [33, 34, 38, 43, 44, 46, 48, 51, 54, 57, 60, 62].contains(i)
    let bg = paper ? 0xead6aa : enamel ? 0xfff9dd : entry.2
    let fg = paper || enamel ? entry.2 : cream
    ink(bg).setFill()
    NSRect(x: 0, y: 0, width: 512, height: 192).fill()
    if band {
        ink(cream).setFill()
        NSRect(x: 0, y: 0, width: 512, height: 67).fill()
    }
    ink(fg).setStroke()
    let border = NSBezierPath(roundedRect: NSRect(x: 11, y: 10, width: 490, height: 172),
                              xRadius: i % 3 == 0 ? 23 : 4, yRadius: i % 3 == 0 ? 23 : 4)
    border.lineWidth = 4
    border.stroke()
    if i >= 16 && !paper {
        // Tapered brush swipes, with two hand-drawn corner flowers.
        ink(fg).setFill()
        let swipe = NSBezierPath()
        swipe.move(to: NSPoint(x: 30, y: 64))
        swipe.curve(to: NSPoint(x: 482, y: 71), controlPoint1: NSPoint(x: 164, y: 62),
                    controlPoint2: NSPoint(x: 396, y: 73))
        swipe.line(to: NSPoint(x: 393, y: 65))
        swipe.line(to: NSPoint(x: 142, y: 60))
        swipe.fill()
        let accent = band ? entry.2 : fg
        for x in [CGFloat(44), CGFloat(468)] {
            ink(accent).setFill()
            if enamel {
                for dy in [CGFloat(31), CGFloat(43)] {
                    NSRect(x: x-18, y: dy, width: 36, height: 5).fill()
                }
                continue
            }
            let mark = NSBezierPath()
            for k in 0..<12 {
                let a = CGFloat(k) * .pi / 6
                let r: CGFloat = k % 2 == 0 ? 18 : 8
                let p = NSPoint(x: x + r * cos(a), y: 37 + r * sin(a))
                if k == 0 { mark.move(to: p) } else { mark.line(to: p) }
            }
            mark.close()
            mark.fill()
            ink(band ? cream : bg).setFill()
            NSBezierPath(ovalIn: NSRect(x: x-4, y: 33, width: 8, height: 8)).fill()
        }
    }
    // Leave room for the low vowel marks above the brush stroke.
    let inset = ["tong", "pharmacy", "sari", "spices", "cycle"].contains(i >= 32 ? trades[i-32][0] : "")
    let centre: CGFloat = inset ? 124 : band ? 125 : 119
    let height: CGFloat = inset ? 61 : band ? 68 : 72
    if !paper && !enamel { lettering(entry.0, height, centre, 0x321f20, 5) }
    lettering(entry.0, height, centre, fg)
    lettering(entry.1, inset ? 30 : 34, inset ? 37 : 39, paper ? 0x272526 : enamel || band ? entry.2 : 0xfff0cd)
    NSGraphicsContext.restoreGraphicsState()
}
let data = atlas.representation(using: .png, properties: [:])!
try data.write(to: URL(fileURLWithPath: "Unreal/Data/Art/Shopfronts.png"))

// Regenerate with swift Tools/shopfronts.swift from the repository root.
// AppKit shapes the Bangla before baking. The game needs no system fonts.
import AppKit

let copy = [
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
    ("বিশুদ্ধ পানি", "তৃষ্ণা মেটায়", 0x21567e)
]
let atlas = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: 2048, pixelsHigh: 768,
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
    let bounds = s.size(withAttributes: attrs)
    NSGraphicsContext.saveGraphicsState()
    let t = NSAffineTransform()
    t.translateX(by: 256 + shift, yBy: y - shift)
    t.rotate(byDegrees: size > 50 ? 1.6 : 0)
    t.scaleX(by: min(1.34, 453 / bounds.width), yBy: 1)
    t.concat()
    s.draw(at: NSPoint(x: -bounds.width/2, y: -bounds.height/2), withAttributes: attrs)
    NSGraphicsContext.restoreGraphicsState()
}
for (i, entry) in copy.enumerated() {
    NSGraphicsContext.saveGraphicsState()
    let t = NSAffineTransform()
    t.translateX(by: CGFloat(i%4*512), yBy: CGFloat(i/4*192))
    t.concat()
    let paper = (8...11).contains(i)
    let cream = i % 2 == 0 ? 0xffdb78 : 0xffefc2
    ink(paper ? 0xead6aa : entry.2).setFill()
    NSRect(x: 0, y: 0, width: 512, height: 192).fill()
    ink(paper ? entry.2 : cream).setStroke()
    let border = NSBezierPath(rect: NSRect(x: 11, y: 10, width: 490, height: 172))
    border.lineWidth = 4
    border.stroke()
    if !paper { lettering(entry.0, 78, 123, 0x321f20, 5) }
    lettering(entry.0, 78, 123, paper ? entry.2 : cream)
    lettering(entry.1, 34, 42, paper ? 0x272526 : 0xfff0cd)
    NSGraphicsContext.restoreGraphicsState()
}
let data = atlas.representation(using: .png, properties: [:])!
try data.write(to: URL(fileURLWithPath: "Unreal/Data/Art/Shopfronts.png"))

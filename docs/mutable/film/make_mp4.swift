// SPDX-License-Identifier: GPL-3.0-only
// Join a folder of PNG frames and a sound file into an mp4 (H.264 + AAC) with macOS's own AVFoundation: no ffmpeg.
//   make_mp4 PNGDIR FPS SOUND.m4a OUT.mp4
import AVFoundation
import CoreGraphics
import ImageIO
import Foundation

let a = CommandLine.arguments
guard a.count == 5, let fps = Int32(a[2]) else { print("make_mp4 PNGDIR FPS SOUND.m4a OUT.mp4"); exit(2) }
let dir = a[1], out = URL(fileURLWithPath: a[4]), tmp = URL(fileURLWithPath: a[4] + ".video.mp4")
let files = try FileManager.default.contentsOfDirectory(atPath: dir).filter { $0.hasSuffix(".png") }.sorted()
func load(_ p: String) -> CGImage {
    let s = CGImageSourceCreateWithURL(URL(fileURLWithPath: p) as CFURL, nil)!
    return CGImageSourceCreateImageAtIndex(s, 0, nil)!
}
let first = load(dir + "/" + files[0]); let w = first.width, h = first.height
try? FileManager.default.removeItem(at: tmp); try? FileManager.default.removeItem(at: out)
let writer = try AVAssetWriter(outputURL: tmp, fileType: .mp4)
let vs: [String: Any] = [AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: w, AVVideoHeightKey: h,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 1_800_000, AVVideoMaxKeyFrameIntervalKey: 50,
                                      AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel]]
let vin = AVAssetWriterInput(mediaType: .video, outputSettings: vs)
vin.expectsMediaDataInRealTime = false
let ad = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: vin, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32ARGB, kCVPixelBufferWidthKey as String: w, kCVPixelBufferHeightKey as String: h])
writer.add(vin)
guard writer.startWriting() else { print("cannot start:", writer.error as Any); exit(1) }
writer.startSession(atSourceTime: .zero)
for (i, f) in files.enumerated() {
    while !vin.isReadyForMoreMediaData { usleep(2000) }
    var pb: CVPixelBuffer?
    CVPixelBufferPoolCreatePixelBuffer(nil, ad.pixelBufferPool!, &pb)
    CVPixelBufferLockBaseAddress(pb!, [])
    let ctx = CGContext(data: CVPixelBufferGetBaseAddress(pb!), width: w, height: h, bitsPerComponent: 8,
                        bytesPerRow: CVPixelBufferGetBytesPerRow(pb!), space: CGColorSpaceCreateDeviceRGB(),
                        bitmapInfo: CGImageAlphaInfo.noneSkipFirst.rawValue)!
    ctx.interpolationQuality = .none
    ctx.draw(load(dir + "/" + f), in: CGRect(x: 0, y: 0, width: w, height: h))
    CVPixelBufferUnlockBaseAddress(pb!, [])
    if !ad.append(pb!, withPresentationTime: CMTime(value: CMTimeValue(i), timescale: fps)) { print("frame", i, "refused:", writer.error as Any); exit(1) }
}
vin.markAsFinished()
let sem = DispatchSemaphore(value: 0)
writer.endSession(atSourceTime: CMTime(value: CMTimeValue(files.count), timescale: fps))
writer.finishWriting { sem.signal() }
sem.wait()
guard writer.status == .completed else { print("video failed:", writer.error as Any); exit(1) }

let comp = AVMutableComposition()
let va = AVURLAsset(url: tmp), aa = AVURLAsset(url: URL(fileURLWithPath: a[3]))
let dur = va.duration
let cv = comp.addMutableTrack(withMediaType: .video, preferredTrackID: kCMPersistentTrackID_Invalid)!
try cv.insertTimeRange(CMTimeRange(start: .zero, duration: dur), of: va.tracks(withMediaType: .video)[0], at: .zero)
if let at = aa.tracks(withMediaType: .audio).first {
    let ca = comp.addMutableTrack(withMediaType: .audio, preferredTrackID: kCMPersistentTrackID_Invalid)!
    try ca.insertTimeRange(CMTimeRange(start: .zero, duration: CMTimeMinimum(dur, aa.duration)), of: at, at: .zero)
} else { print("no sound track in", a[3]); exit(1) }
let ex = AVAssetExportSession(asset: comp, presetName: AVAssetExportPresetPassthrough)!
ex.outputURL = out; ex.outputFileType = .mp4; ex.shouldOptimizeForNetworkUse = true
ex.exportAsynchronously { sem.signal() }
sem.wait()
try? FileManager.default.removeItem(at: tmp)
guard ex.status == .completed else { print("join failed:", ex.error as Any); exit(1) }
print(out.lastPathComponent, files.count, "frames,", String(format: "%.1f s,", dur.seconds), (try! FileManager.default.attributesOfItem(atPath: out.path)[.size] as! Int) / 1024, "KB")

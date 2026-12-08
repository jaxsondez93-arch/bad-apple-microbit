let baRunning = false

// A 256-byte context table precedes the 16-bit arithmetic-coded pixel stream.
let baLow = 0
let baHigh = 65535
let baCode = 0
let baBitOffset = 2048

function baBit(video: Buffer) {
    const pos = baBitOffset++
    return (video[pos >> 3] >> (7 - (pos & 7))) & 1
}

//% shim=baDecoder::reset
function baResetDecoder(video: Buffer, width: number, height: number) {
    baLow = 0
    baHigh = 65535
    baCode = 0
    baBitOffset = 2048
    for (let i = 0; i < 16; ++i) baCode = (baCode << 1) | baBit(video)
}

function baChange(video: Buffer, context: number) {
    const split = baLow + (((baHigh - baLow + 1) * video[context]) >> 8)
    const changed = baCode < split ? 0 : 1
    if (changed) baLow = split
    else baHigh = split - 1
    while (true) {
        let base = 0
        if (baLow >= 32768) base = 32768
        else if (baHigh >= 32768) {
            if (baLow >= 16384 && baHigh < 49152) base = 16384
            else break
        }
        baLow = (baLow - base) << 1
        baHigh = ((baHigh - base) << 1) | 1
        baCode = ((baCode - base) << 1) | baBit(video)
    }
    return changed
}

function baPixel(frame: Buffer, p: number) {
    return (frame[p >> 3] >> (p & 7)) & 1
}

//% shim=baDecoder::decode
function baDecode(video: Buffer, frame: Buffer, old: Buffer) {
    const width = baWidth
    const height = baHeight
    const stride = width + 2
    for (let y = 1; y <= height; ++y) {
        const row = y * stride
        for (let x = 1; x <= width; ++x) {
            const p = row + x
            const base = baPixel(old, p)
            const context = (baPixel(frame, p - 1) | (baPixel(frame, p - stride) << 1) |
                (baPixel(frame, p - stride - 1) << 2) | (baPixel(frame, p - stride + 1) << 3) |
                (baPixel(old, p - 1) << 4) | (baPixel(old, p + 1) << 5) |
                (baPixel(old, p - stride) << 6) | (baPixel(old, p + stride) << 7)) ^ (255 * base)
            const shift = p & 7
            frame[p >> 3] = (frame[p >> 3] & ~(1 << shift)) | ((baChange(video, context) ^ base) << shift)
        }
    }
}

function baWait(until: number) {
    const delay = until - input.runningTime()
    basic.pause(Math.max(1, delay))
}

function baDraw(target: Bitmap, frame: Buffer, old: Buffer) {
    const stride = baWidth + 2
    for (let y = 0; y < baHeight; ++y) {
        const row = (y + 1) * stride + 1
        const top = Math.idiv(y * 120, baHeight)
        const height = Math.idiv((y + 1) * 120, baHeight) - top
        let start = 0
        let color = -1
        for (let x = 0; x <= baWidth; ++x) {
            const p = row + x
            let next = -1
            if (x < baWidth) {
                const pixel = baPixel(frame, p)
                if (pixel != baPixel(old, p)) next = pixel
            }
            if (next != color) {
                if (color >= 0) {
                    const left = Math.idiv(start * 160, baWidth)
                    target.fillRect(left, top, Math.idiv(x * 160, baWidth) - left, height, color ? 1 : 15)
                }
                start = x
                color = next
            }
        }
    }
}

function play_bad_apple() {
    if (baRunning) return
    baRunning = true
    const target = screen()
    const frameBytes = ((baWidth + 2) * (baHeight + 2) + 7) >> 3
    let frame = pins.createBuffer(frameBytes)
    let old = pins.createBuffer(frameBytes)
    target.fill(15)
    baResetDecoder(baVideo, baWidth, baHeight)
    const start = input.runningTime()
    for (let i = 0; i < baFrames; ++i) {
        baDecode(baVideo, frame, old)
        baWait(start + Math.idiv(i * 1000, baFps))
        baDraw(target, frame, old)
        const swap = old
        old = frame
        frame = swap
    }
    baWait(start + Math.idiv(baFrames * 1000, baFps))
    baRunning = false
}

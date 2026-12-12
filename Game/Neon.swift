import SwiftUI
import Combine

@main
struct NeonRun: App {
    var body: some Scene {
        WindowGroup { Arcade() }
    }
}

struct Arcade: View {
    @Environment(\.scenePhase) private var phase
    @State private var frame: CGImage?
    @State private var ready = false
    @State private var pressed = false
    @AppStorage("record") private var record = 0
    private let clock = Timer.publish(every: 0.04, on: .main, in: .common).autoconnect()

    private func render() {
        let data = Data(bytes: frameGame()!, count: 184 * 224 * 4)
        guard let provider = CGDataProvider(data: data as CFData) else { return }
        let format = CGBitmapInfo.byteOrder32Little.union(CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipFirst.rawValue))
        frame = CGImage(width: 184, height: 224, bitsPerComponent: 8, bitsPerPixel: 32,
                        bytesPerRow: 736, space: CGColorSpaceCreateDeviceRGB(),
                        bitmapInfo: format, provider: provider, decode: nil,
                        shouldInterpolate: false, intent: .defaultIntent)
        if Int(gameBest()) > record { record = Int(gameBest()) }
    }

    var body: some View {
        ZStack {
            Color.black
            GeometryReader { geo in
                if let picture = frame {
                    Image(decorative: picture, scale: 1)
                        .interpolation(.none).resizable()
                        .frame(width: geo.size.width, height: geo.size.height)
                        .contentShape(Rectangle())
                        .gesture(DragGesture(minimumDistance: 0)
                            .onChanged { event in
                                guard !pressed else { return }
                                pressed = true
                                tapGame(Int32(event.location.x * 184 / geo.size.width),
                                        Int32(event.location.y * 224 / geo.size.height))
                                render()
                            }
                            .onEnded { _ in pressed = false })
                }
            }
            #if os(iOS)
            .aspectRatio(184.0 / 224.0, contentMode: .fit)
            #endif
        }
        .ignoresSafeArea()
        .onAppear {
            if !ready { startGame(Int32(record)); ready = true }
            render()
        }
        .onReceive(clock) { _ in
            if phase == .active && gameState() == 1 { tickGame(); render() }
        }
        .onChange(of: phase) { _, value in
            if value != .active { pressed = false; pauseGame(); render() }
        }
    }
}

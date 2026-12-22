import CoreGraphics
import CoreMIDI
import Foundation

func fail(_ message: String) -> Never {
    FileHandle.standardError.write((message + "\n").data(using: .utf8)!)
    exit(1)
}

func printJSON(_ value: Any) {
    guard let data = try? JSONSerialization.data(withJSONObject: value), let text = String(data: data, encoding: .utf8) else {
        fail("could not write JSON")
    }
    print(text)
    fflush(stdout)
}

func endpointName(_ endpoint: MIDIEndpointRef) -> String {
    var name: Unmanaged<CFString>?
    guard MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name) == noErr, let value = name else {
        return ""
    }
    return value.takeRetainedValue() as String
}

func endpoints(_ count: Int, _ get: (Int) -> MIDIEndpointRef) -> [(String, MIDIEndpointRef)] {
    (0..<count).map { index in
        let endpoint = get(index)
        return (endpointName(endpoint), endpoint)
    }
}

func sources() -> [(String, MIDIEndpointRef)] {
    endpoints(MIDIGetNumberOfSources()) { MIDIGetSource($0) }
}

func destinations() -> [(String, MIDIEndpointRef)] {
    endpoints(MIDIGetNumberOfDestinations()) { MIDIGetDestination($0) }
}

func makeClient() -> MIDIClientRef {
    var client = MIDIClientRef()
    guard MIDIClientCreate("jlhelper" as CFString, nil, nil, &client) == noErr else {
        fail("could not create a MIDI client")
    }
    return client
}

func messageBytes(_ word: UInt32) -> [Int] {
    let status = Int((word >> 16) & 0xFF)
    let first  = Int((word >> 8) & 0x7F)
    let second = Int(word & 0x7F)
    switch status & 0xF0 {
    case 0xC0, 0xD0:
        return [status, first]
    default:
        return [status, first, second]
    }
}

func listen(seconds: Double, names: [String]) {
    let client = makeClient()
    let start = Date()
    let available = sources()

    for name in names {
        guard let (_, endpoint) = available.first(where: { $0.0 == name }) else {
            fail("no MIDI source named \(name); sources: \(available.map { $0.0 }.joined(separator: ", "))")
        }
        var port = MIDIPortRef()
        let status = MIDIInputPortCreateWithProtocol(client, "listen \(name)" as CFString, ._1_0, &port) { list, _ in
            let elapsed = Date().timeIntervalSince(start)
            for packet in list.unsafeSequence() {
                let count = Int(packet.pointee.wordCount)
                withUnsafeBytes(of: packet.pointee.words) { raw in
                    for word in raw.bindMemory(to: UInt32.self).prefix(count) where (word >> 28) == 0x2 {
                        printJSON(["source": name, "t": elapsed, "bytes": messageBytes(word)])
                    }
                }
            }
        }
        guard status == noErr, MIDIPortConnectSource(port, endpoint, nil) == noErr else {
            fail("could not listen to \(name)")
        }
    }
    printJSON(["ready": names.count])
    RunLoop.main.run(until: Date().addingTimeInterval(seconds))
}

func send(name: String, hex: String) {
    guard let (_, endpoint) = destinations().first(where: { $0.0 == name }) else {
        fail("no MIDI destination named \(name); destinations: \(destinations().map { $0.0 }.joined(separator: ", "))")
    }
    var bytes: [UInt8] = []
    var index = hex.startIndex
    while index < hex.endIndex {
        let next = hex.index(index, offsetBy: 2, limitedBy: hex.endIndex) ?? hex.endIndex
        guard let byte = UInt8(hex[index..<next], radix: 16) else {
            fail("not hexadecimal bytes: \(hex)")
        }
        bytes.append(byte)
        index = next
    }
    let client = makeClient()
    var port = MIDIPortRef()
    guard MIDIOutputPortCreate(client, "send" as CFString, &port) == noErr else {
        fail("could not create a MIDI output port")
    }
    var list = MIDIPacketList()
    let packet = MIDIPacketListInit(&list)
    guard MIDIPacketListAdd(&list, MemoryLayout<MIDIPacketList>.size, packet, 0, bytes.count, bytes) != nil,
          MIDISend(port, endpoint, &list) == noErr else {
        fail("could not send to \(name)")
    }
    Thread.sleep(forTimeInterval: 0.1)
}

func windows(owner: String, prefix: String) {
    guard let list = CGWindowListCopyWindowInfo([.optionAll], kCGNullWindowID) as? [[String: Any]] else {
        fail("could not read the window list")
    }
    let found = list.compactMap { window -> [String: Any]? in
        guard (window[kCGWindowOwnerName as String] as? String) == owner,
              let title = window[kCGWindowName as String] as? String, title.hasPrefix(prefix),
              let number = window[kCGWindowNumber as String] as? Int else {
            return nil
        }
        return ["id": number, "title": title]
    }
    printJSON(found)
}

let arguments = Array(CommandLine.arguments.dropFirst())

switch arguments.first {
case "sources":
    printJSON(sources().map { $0.0 })
case "destinations":
    printJSON(destinations().map { $0.0 })
case "listen":
    guard arguments.count >= 4, arguments[1] == "--seconds", let seconds = Double(arguments[2]) else {
        fail("usage: jlhelper listen --seconds S SOURCE...")
    }
    listen(seconds: seconds, names: Array(arguments.dropFirst(3)))
case "send":
    guard arguments.count == 3 else {
        fail("usage: jlhelper send DESTINATION HEXBYTES")
    }
    send(name: arguments[1], hex: arguments[2])
case "windows":
    guard arguments.count == 3 else {
        fail("usage: jlhelper windows OWNER TITLEPREFIX")
    }
    windows(owner: arguments[1], prefix: arguments[2])
default:
    fail("usage: jlhelper sources | destinations | listen --seconds S SOURCE... | send DESTINATION HEXBYTES | windows OWNER TITLEPREFIX")
}

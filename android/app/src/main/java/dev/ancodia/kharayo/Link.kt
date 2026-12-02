// SPDX-License-Identifier: MPL-2.0
package dev.ancodia.kharayo

import android.content.Context
import android.media.midi.MidiDevice
import android.media.midi.MidiDeviceInfo
import android.media.midi.MidiInputPort
import android.media.midi.MidiManager
import android.media.midi.MidiOutputPort
import android.media.midi.MidiReceiver
import android.os.Handler
import android.os.Looper
import java.io.ByteArrayOutputStream
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

/** Cuts the stream a MIDI port delivers into whole messages (a SysEx can arrive in pieces; real-time bytes are dropped). */
class Framer(private val emit: (ByteArray) -> Unit) {
    private val sys = ByteArrayOutputStream()
    private var inSys = false
    private val msg = ByteArray(3)
    private var n = 0
    private var need = 0

    fun feed(d: ByteArray, off: Int, cnt: Int) {
        for (k in off until off + cnt) {
            val b = d[k].toInt() and 0xFF
            when {
                b >= 0xF8 -> {}
                b == 0xF0 -> { sys.reset(); sys.write(b); inSys = true; n = 0; need = 0 }
                b == 0xF7 -> if (inSys) { sys.write(b); inSys = false; emit(sys.toByteArray()) }
                b >= 0xF1 -> { inSys = false; n = 0; need = 0 }
                b >= 0x80 -> { inSys = false; msg[0] = b.toByte(); n = 1; need = if (b in 0xC0..0xDF) 2 else 3 }
                inSys -> sys.write(b)
                need > 0 && n > 0 -> { msg[n++] = b.toByte(); if (n == need) { emit(msg.copyOf(need)); n = 1 } }
            }
        }
    }
}

/**
 * The FM-1 over android.media.midi. The device has a DAW port and an editor port (the second); older firmware has one. The ports are
 * found by asking: HELLO goes out of each input port, and the output port that answers with HELLO's reply is the editor's.
 */
class Link(
    context: Context,
    private val onMessage: (ByteArray) -> Unit,
    private val onAttached: () -> Unit,
    private val onGone: () -> Unit,
) {
    private val mm = context.getSystemService(Context.MIDI_SERVICE) as MidiManager
    private val main = Handler(Looper.getMainLooper())
    private val worker = Executors.newSingleThreadExecutor()    // finding the FM-1 (blocks)
    private val writer = Executors.newSingleThreadExecutor()    // everything sent, in order, so messages never interleave
    private var device: MidiDevice? = null
    private var inPort: MidiInputPort? = null
    private var outPort: MidiOutputPort? = null
    @Volatile private var sink: ((Int, ByteArray) -> Unit)? = null

    init {
        mm.registerDeviceCallback(object : MidiManager.DeviceCallback() {
            override fun onDeviceAdded(info: MidiDeviceInfo) { onAttached() }
            override fun onDeviceRemoved(info: MidiDeviceInfo) {
                if (device?.info?.id == info.id) { close(); onGone() }
            }
        }, main)
    }

    val connected get() = inPort != null

    /** -> the device's name, or throws with a message for the status line. */
    fun open(callback: (Result<String>) -> Unit) {
        worker.execute { callback(runCatching { find() }) }
    }

    fun send(bytes: ByteArray) {
        val p = inPort ?: return
        writer.execute { try { p.send(bytes, 0, bytes.size) } catch (_: Exception) {} }
    }

    fun close() {
        sink = null
        runCatching { outPort?.close() }; runCatching { inPort?.close() }; runCatching { device?.close() }
        outPort = null; inPort = null; device = null
    }

    private fun name(i: MidiDeviceInfo) = listOfNotNull(
        i.properties.getString(MidiDeviceInfo.PROPERTY_MANUFACTURER),
        i.properties.getString(MidiDeviceInfo.PROPERTY_PRODUCT),
        i.properties.getString(MidiDeviceInfo.PROPERTY_NAME),
    ).joinToString(" ")

    private fun find(): String {
        close()
        val all = mm.devices.filter { it.inputPortCount > 0 && it.outputPortCount > 0 && it.type == MidiDeviceInfo.TYPE_USB }
        if (all.isEmpty()) throw IllegalStateException("No FM-1 found. Plug it in over USB-C (a data cable; the phone may need an OTG adapter).")
        val like = Regex("fm-?1|kharayo|pid\\.codes", RegexOption.IGNORE_CASE)
        val cands = all.filter { like.containsMatchIn(name(it)) }.ifEmpty { all }
        for (info in cands) {
            val dev = openDevice(info) ?: continue
            val found = probe(dev)
            if (found != null) {
                device = dev; inPort = found.first; outPort = found.second
                return name(info).ifBlank { "FM-1" } + " (USB)"
            }
            runCatching { dev.close() }
        }
        throw IllegalStateException("The FM-1 did not answer on any MIDI port. Is it the KHARAYO firmware? Unplug it, plug it in again and retry.")
    }

    private fun openDevice(info: MidiDeviceInfo): MidiDevice? {
        var d: MidiDevice? = null
        val latch = CountDownLatch(1)
        mm.openDevice(info, { d = it; latch.countDown() }, main)
        latch.await(3, TimeUnit.SECONDS)
        return d
    }

    /** -> the (input, output) ports of the editor, left open and wired to [onMessage], or null. */
    private fun probe(dev: MidiDevice): Pair<MidiInputPort, MidiOutputPort>? {
        val info = dev.info
        val outs = (0 until info.outputPortCount).mapNotNull { dev.openOutputPort(it) }
        if (outs.size != info.outputPortCount) { outs.forEach { runCatching { it.close() } }; return null }
        val hello = byteArrayOf(0xF0.toByte(), 0x7D, 0x41, 0x01, 0xF7.toByte())
        var answered = -1
        var latch = CountDownLatch(1)
        sink = { o, m -> if (m.size >= 5 && (m[0].toInt() and 0xFF) == 0xF0 && m[3].toInt() == 1 && answered < 0) { answered = o; latch.countDown() } }
        outs.forEachIndexed { o, port ->
            val framer = Framer { m -> sink?.invoke(o, m) }
            port.connect(object : MidiReceiver() { override fun onSend(d: ByteArray, off: Int, cnt: Int, ts: Long) = framer.feed(d, off, cnt) })
        }
        // the editor's port is the second, so the likeliest pair is tried first
        val order = (0 until info.inputPortCount).sortedByDescending { it }
        var result: Pair<MidiInputPort, MidiOutputPort>? = null
        for (i in order) {
            val inp = dev.openInputPort(i) ?: continue
            answered = -1; latch = CountDownLatch(1)
            try { inp.send(hello, 0, hello.size) } catch (_: Exception) { inp.close(); continue }
            if (latch.await(700, TimeUnit.MILLISECONDS) && answered >= 0) {
                val chosen = answered
                sink = { o, m -> if (o == chosen) onMessage(m) }
                outs.forEachIndexed { o, p -> if (o != chosen) runCatching { p.close() } }
                result = inp to outs[chosen]
                break
            }
            inp.close()
        }
        if (result == null) { sink = null; outs.forEach { runCatching { it.close() } } }
        return result
    }
}

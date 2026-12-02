// SPDX-License-Identifier: MPL-2.0
package dev.ancodia.kharayo

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioDeviceInfo
import android.media.AudioFormat
import android.media.AudioManager
import android.media.AudioRecord
import android.media.AudioTrack
import android.media.MediaRecorder
import kotlin.math.abs

/** The FM-1's USB audio (its input on the phone), played on the phone's own output, never back into the FM-1 and never the microphone. */
class Monitor(context: Context) {
    private val am = context.getSystemService(Context.AUDIO_SERVICE) as AudioManager
    @Volatile private var running = false
    @Volatile private var vol = 0.8f
    @Volatile private var peaks = floatArrayOf(0f, 0f)
    private var thread: Thread? = null

    /** -> the input's name; throws with a message for the status line. Needs RECORD_AUDIO already. */
    fun start(): String {
        stop()
        val usb = am.getDevices(AudioManager.GET_DEVICES_INPUTS).firstOrNull { it.type == AudioDeviceInfo.TYPE_USB_DEVICE || it.type == AudioDeviceInfo.TYPE_USB_HEADSET }
            ?: throw IllegalStateException("Android lists no USB audio input. Is the FM-1 plugged in, and its USB audio on?")
        val outs = am.getDevices(AudioManager.GET_DEVICES_OUTPUTS)
        val out = outs.firstOrNull { it.type == AudioDeviceInfo.TYPE_WIRED_HEADPHONES || it.type == AudioDeviceInfo.TYPE_WIRED_HEADSET }
            ?: outs.firstOrNull { it.type == AudioDeviceInfo.TYPE_BLUETOOTH_A2DP }
            ?: outs.firstOrNull { it.type == AudioDeviceInfo.TYPE_BUILTIN_SPEAKER }
        val rate = 48000
        val inBuf = AudioRecord.getMinBufferSize(rate, AudioFormat.CHANNEL_IN_STEREO, AudioFormat.ENCODING_PCM_16BIT).coerceAtLeast(4096) * 2
        val rec = AudioRecord.Builder()
            .setAudioSource(MediaRecorder.AudioSource.UNPROCESSED)
            .setAudioFormat(AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setSampleRate(rate).setChannelMask(AudioFormat.CHANNEL_IN_STEREO).build())
            .setBufferSizeInBytes(inBuf).build()
        if (rec.state != AudioRecord.STATE_INITIALIZED) { rec.release(); throw IllegalStateException("Android would not open the USB audio input.") }
        rec.setPreferredDevice(usb)
        val outBuf = AudioTrack.getMinBufferSize(rate, AudioFormat.CHANNEL_OUT_STEREO, AudioFormat.ENCODING_PCM_16BIT).coerceAtLeast(2048)
        val track = AudioTrack.Builder()
            .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            .setAudioFormat(AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setSampleRate(rate).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build())
            .setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY)
            .setBufferSizeInBytes(outBuf * 2).build()
        if (out != null) track.setPreferredDevice(out)
        running = true
        thread = Thread {
            val buf = ShortArray(512)
            rec.startRecording(); track.play()
            while (running) {
                val n = rec.read(buf, 0, buf.size)
                if (n <= 0) continue
                var l = 0; var r = 0
                for (k in 0 until n step 2) { l = maxOf(l, abs(buf[k].toInt())); if (k + 1 < n) r = maxOf(r, abs(buf[k + 1].toInt())) }
                peaks = floatArrayOf(l / 32768f, r / 32768f)
                val g = vol
                for (k in 0 until n) buf[k] = (buf[k] * g).toInt().coerceIn(-32768, 32767).toShort()
                track.write(buf, 0, n)
            }
            rec.stop(); rec.release(); track.stop(); track.release()
        }.also { it.isDaemon = true; it.start() }
        return (usb.productName?.toString() ?: "FM-1") + " (USB audio)"
    }

    fun volume(v: Float) { vol = v.coerceIn(0f, 1f) }
    fun level() = "[${peaks[0]},${peaks[1]}]"
    fun stop() { running = false; thread?.join(500); thread = null; peaks = floatArrayOf(0f, 0f) }
}

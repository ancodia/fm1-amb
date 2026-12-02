// SPDX-License-Identifier: MPL-2.0
package dev.ancodia.kharayo

import android.Manifest
import android.annotation.SuppressLint
import android.content.pm.PackageManager
import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.view.View
import android.view.WindowManager
import android.webkit.JavascriptInterface
import android.webkit.ValueCallback
import android.webkit.WebChromeClient
import android.webkit.WebResourceRequest
import android.webkit.WebResourceResponse
import android.webkit.WebView
import android.webkit.WebViewClient
import androidx.webkit.WebViewAssetLoader
import org.json.JSONArray
import org.json.JSONObject

/** The KHARAYO editor (web/editor, in the app's assets) in a WebView, with the FM-1's USB MIDI given to it by [Link]. */
class MainActivity : Activity() {
    private lateinit var web: WebView
    private lateinit var link: Link
    private var chooser: ValueCallback<Array<Uri>>? = null
    private var pendingSave: String? = null
    private lateinit var monitor: Monitor

    private fun js(code: String) = runOnUiThread { if (::web.isInitialized) web.evaluateJavascript(code, null) }

    inner class Bridge {
        @JavascriptInterface fun open() {
            link.open { r ->
                val o = JSONObject()
                r.onSuccess { o.put("ok", true).put("name", it) }.onFailure { o.put("ok", false).put("error", it.message ?: "Could not open the FM-1.") }
                js("window.khOpened(${o})")
            }
        }
        @JavascriptInterface fun send(json: String) {
            val a = JSONArray(json)
            link.send(ByteArray(a.length()) { a.getInt(it).toByte() })
        }
        @JavascriptInterface fun save(name: String, text: String) {      // "Save patch": the system's file picker
            pendingSave = text
            runOnUiThread {
                startActivityForResult(Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("application/json").putExtra(Intent.EXTRA_TITLE, name), SAVE)
            }
        }
    }

    private fun startAudio() {
        Thread {
            val o = JSONObject()
            try { o.put("ok", true).put("label", monitor.start()) } catch (e: Exception) { o.put("ok", false).put("error", e.message ?: "Could not open the audio.") }
            js("window.khAudioStarted(${o})")
        }.start()
    }

    inner class Audio {          // Listen: the FM-1's USB audio, played on the phone
        @JavascriptInterface fun start() {
            if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) startAudio()
            else runOnUiThread { requestPermissions(arrayOf(Manifest.permission.RECORD_AUDIO), AUDIO) }
        }
        @JavascriptInterface fun stop() { monitor.stop() }
        @JavascriptInterface fun volume(v: Float) { monitor.volume(v) }
        @JavascriptInterface fun level(): String = monitor.level()
    }

    override fun onRequestPermissionsResult(code: Int, perms: Array<out String>, res: IntArray) {
        super.onRequestPermissionsResult(code, perms, res)
        if (code != AUDIO) return
        if (res.isNotEmpty() && res[0] == PackageManager.PERMISSION_GRANTED) startAudio()
        else js("window.khAudioStarted({ok:false,error:'Audio permission refused. Allow the microphone for this app in Android settings (Apps > KHARAYO editor > Permissions): the FM-1 arrives as a USB audio input.'})")
    }

    @SuppressLint("SetJavaScriptEnabled")
    override fun onCreate(b: Bundle?) {
        super.onCreate(b)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        monitor = Monitor(this)
        link = Link(
            this,
            onMessage = { m -> js("window.khRecv&&khRecv([${m.joinToString(",") { (it.toInt() and 0xFF).toString() }}])") },
            onAttached = { js("window.ambAttached&&ambAttached()") },
            onGone = { js("window.ambGone&&ambGone()") },
        )
        val loader = WebViewAssetLoader.Builder().addPathHandler("/assets/", WebViewAssetLoader.AssetsPathHandler(this)).build()
        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.setBackgroundColor(0xFF1A1226.toInt())
        web.addJavascriptInterface(Bridge(), "KhNative")
        web.addJavascriptInterface(Audio(), "KhAudio")
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(v: WebView, r: WebResourceRequest): WebResourceResponse? = loader.shouldInterceptRequest(r.url)
            override fun shouldOverrideUrlLoading(v: WebView, r: WebResourceRequest) = r.url.host != "appassets.androidplatform.net"
        }
        web.webChromeClient = object : WebChromeClient() {
            override fun onShowFileChooser(v: WebView, cb: ValueCallback<Array<Uri>>, p: FileChooserParams): Boolean {   // "Load patch"
                chooser?.onReceiveValue(null); chooser = cb
                startActivityForResult(Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), LOAD)
                return true
            }
        }
        setContentView(web)
        web.setOnApplyWindowInsetsListener { v, i -> v.setPadding(i.systemWindowInsetLeft, i.systemWindowInsetTop, i.systemWindowInsetRight, i.systemWindowInsetBottom); i }
        web.loadUrl("https://appassets.androidplatform.net/assets/editor/index.html")
    }

    override fun onActivityResult(code: Int, result: Int, data: Intent?) {
        super.onActivityResult(code, result, data)
        val uri = if (result == RESULT_OK) data?.data else null
        when (code) {
            LOAD -> { chooser?.onReceiveValue(if (uri != null) arrayOf(uri) else null); chooser = null }
            SAVE -> {
                val t = pendingSave; pendingSave = null
                if (uri != null && t != null) contentResolver.openOutputStream(uri)?.use { it.write(t.toByteArray()) }
            }
        }
    }

    override fun onNewIntent(intent: Intent) { super.onNewIntent(intent); js("window.ambAttached&&ambAttached()") }

    @Deprecated("kept simple: back leaves the app") override fun onBackPressed() { finish() }

    override fun onDestroy() { monitor.stop(); link.close(); super.onDestroy() }

    private companion object { const val LOAD = 1; const val SAVE = 2; const val AUDIO = 3 }
}

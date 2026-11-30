// SPDX-License-Identifier: MPL-2.0
package org.amb1.editor

import android.annotation.SuppressLint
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

/** The AMB-1 editor (web/editor, in the app's assets) in a WebView, with the FM-1's USB MIDI given to it by [Link]. */
class MainActivity : Activity() {
    private lateinit var web: WebView
    private lateinit var link: Link
    private var chooser: ValueCallback<Array<Uri>>? = null
    private var pendingSave: String? = null

    private fun js(code: String) = runOnUiThread { if (::web.isInitialized) web.evaluateJavascript(code, null) }

    inner class Bridge {
        @JavascriptInterface fun open() {
            link.open { r ->
                val o = JSONObject()
                r.onSuccess { o.put("ok", true).put("name", it) }.onFailure { o.put("ok", false).put("error", it.message ?: "Could not open the FM-1.") }
                js("window.ambOpened(${o})")
            }
        }
        @JavascriptInterface fun send(json: String) {
            val a = JSONArray(json)
            link.send(ByteArray(a.length()) { a.getInt(it).toByte() })
        }
        @JavascriptInterface fun save(name: String, text: String) {      // "Save piece": the system's file picker
            pendingSave = text
            runOnUiThread {
                startActivityForResult(Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("application/json").putExtra(Intent.EXTRA_TITLE, name), SAVE)
            }
        }
    }

    @SuppressLint("SetJavaScriptEnabled")
    override fun onCreate(b: Bundle?) {
        super.onCreate(b)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        link = Link(
            this,
            onMessage = { m -> js("window.ambRecv&&ambRecv([${m.joinToString(",") { (it.toInt() and 0xFF).toString() }}])") },
            onAttached = { js("window.ambAttached&&ambAttached()") },
            onGone = { js("window.ambGone&&ambGone()") },
        )
        val loader = WebViewAssetLoader.Builder().addPathHandler("/assets/", WebViewAssetLoader.AssetsPathHandler(this)).build()
        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.setBackgroundColor(0xFF131616.toInt())
        web.addJavascriptInterface(Bridge(), "AmbNative")
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(v: WebView, r: WebResourceRequest): WebResourceResponse? = loader.shouldInterceptRequest(r.url)
            override fun shouldOverrideUrlLoading(v: WebView, r: WebResourceRequest) = r.url.host != "appassets.androidplatform.net"
        }
        web.webChromeClient = object : WebChromeClient() {
            override fun onShowFileChooser(v: WebView, cb: ValueCallback<Array<Uri>>, p: FileChooserParams): Boolean {   // "Load piece"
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

    override fun onDestroy() { link.close(); super.onDestroy() }

    private companion object { const val LOAD = 1; const val SAVE = 2 }
}

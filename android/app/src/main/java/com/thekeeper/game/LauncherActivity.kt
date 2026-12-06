package com.thekeeper.game

import android.content.Intent
import android.content.pm.ActivityInfo
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.util.zip.CRC32
import java.util.zip.ZipInputStream

/**
 * First screen of The Keeper. The game itself needs two things in the app's
 * internal files dir before it can run:
 *
 *  - zelda3.sfc — the player's own US A Link to the Past ROM. It is NEVER
 *    shipped with the app; the player picks it once with the system file
 *    picker and it is verified (CRC32) before it is accepted.
 *  - zelda3_assets.bps + zelda3.ini — shipped inside the APK (assets/) and
 *    copied to filesDir on first run. The engine applies the .bps patch to
 *    the ROM in memory (see LoadAssets() in src/main.c), so no patched
 *    assets file has to be stored anywhere.
 *
 * This screen never fails silent: it shows the build number, the ROM that
 * is installed (path, size, CRC32 vs the expected US ROM), the assets
 * patch status, and — if the engine died at startup — the exact error plus
 * the tail of keeper_boot.log, the engine's startup diary. A black screen
 * with no message used to mean no clue at all; that must never happen again.
 *
 * If the ROM is already installed, this screen goes straight to the game
 * after a short beat (unless it was opened with the "stay" flag, e.g. from
 * the in-game menu) — long enough to read the status above.
 */
class LauncherActivity : ComponentActivity() {

    companion object {
        // CRC32 (IEEE) of the headerless US A Link to the Past ROM (1,048,576 bytes).
        private const val EXPECTED_ROM_CRC32 = 0x777AAC2FL
        private const val ROM_NAME = "zelda3.sfc"
        private const val BPS_NAME = "zelda3_assets.bps"
        private const val INI_NAME = "zelda3.ini"
        // Written by the engine (Die() in src/main.c) when startup fails
        // on Android, where there is no console to show the error on.
        // The launcher shows it here instead of a black screen.
        private const val ERROR_NAME = "keeper_error.txt"
        // Written by the engine (BootLog() in src/main.c) at every startup
        // milestone, so a silent failure still names its last good step.
        private const val BOOT_LOG_NAME = "keeper_boot.log"
        // How long the status screen stays up before auto-starting the game.
        private const val AUTO_START_DELAY_MS = 1500L
    }

    private lateinit var statusText: TextView
    private lateinit var logText: TextView
    private lateinit var playButton: Button
    private val handler = Handler(Looper.getMainLooper())
    private var autoStartPending = false

    private val pickRom = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
        if (uri != null) installRom(uri)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        // Fixed landscape, set in code as well as the manifest: on 0.1.1
        // the manifest's sensorLandscape did not stop this screen from
        // rendering sideways (portrait content on a landscape display)
        // after Quit to menu, so the orientation is pinned here too.
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE

        // Landscape layout: the game is landscape, so this screen must
        // be too. Two columns — status and the boot-log tail on the
        // left, buttons on the right — instead of the tall portrait
        // stack 0.1.1 used.
        val left = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.5f)
            setPadding(0, 0, 32, 0)
        }
        val right = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
        }
        val layout = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
            setPadding(48, 32, 48, 32)
        }
        val title = TextView(this).apply {
            text = "The Keeper"
            textSize = 32f
            gravity = Gravity.CENTER
        }
        val buildText = TextView(this).apply {
            text = "Build ${BuildConfig.VERSION_NAME} (${BuildConfig.VERSION_CODE})" +
                " • commit ${BuildConfig.KEEPER_COMMIT}" +
                " • ${BuildConfig.KEEPER_BUILD_DATE}"
            textSize = 14f
            gravity = Gravity.CENTER
            setPadding(0, 8, 0, 0)
        }
        val intro = TextView(this).apply {
            text = "A Link to the Past, rebuilt as Lakeview Keep.\n\n" +
                "To play, pick your own US copy of A Link to the Past " +
                "(zelda3.sfc). The ROM stays on your device — it is never " +
                "uploaded or shared. The game also needs the assets patch " +
                "that ships inside this app."
            textSize = 18f
            gravity = Gravity.CENTER
            setPadding(0, 16, 0, 0)
        }
        statusText = TextView(this).apply {
            textSize = 17f
            gravity = Gravity.CENTER
            setPadding(0, 24, 0, 8)
        }
        logText = TextView(this).apply {
            textSize = 13f
            gravity = Gravity.START
            setPadding(0, 8, 0, 8)
            typeface = android.graphics.Typeface.MONOSPACE
        }
        val chooseButton = Button(this).apply {
            text = "Choose ROM file"
            textSize = 18f
            setOnClickListener { pickRom.launch(arrayOf("*/*")) }
        }
        playButton = Button(this).apply {
            text = "Play"
            textSize = 18f
            isEnabled = false
            setOnClickListener { startGame() }
        }
        val about = TextView(this).apply {
            text = "The Keeper is a fan-made total conversion built on the " +
                "open-source zelda3 reimplementation (MIT), SDL2 and Opus. " +
                "The Legend of Zelda: A Link to the Past is © Nintendo; " +
                "bring your own legally obtained ROM."
            textSize = 13f
            gravity = Gravity.CENTER
            setPadding(0, 32, 0, 0)
        }
        left.addView(title)
        left.addView(buildText)
        left.addView(intro)
        left.addView(statusText)
        left.addView(logText)
        right.addView(chooseButton)
        right.addView(playButton)
        right.addView(about)
        layout.addView(left)
        layout.addView(right)
        setContentView(ScrollView(this).apply { addView(layout) })

        refreshStatus()
    }

    override fun onResume() {
        super.onResume()
        // Re-assert landscape every time this screen comes back (e.g.
        // from the game): on 0.1.1 it came back sideways, a portrait
        // window on a landscape display.
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
    }

    override fun onDestroy() {
        handler.removeCallbacksAndMessages(null)
        super.onDestroy()
    }

    /** Rebuilds the whole status block from what is actually on disk. */
    private fun refreshStatus() {
        val romFile = File(filesDir, ROM_NAME)
        val bpsFile = File(filesDir, BPS_NAME)
        val lines = StringBuilder()

        // ROM: path, size, CRC32 vs the expected US ROM.
        if (romFile.exists() && romFile.length() > 0) {
            val crc = crc32Of(romFile)
            val crcText = if (crc == null) {
                "CRC32 unreadable"
            } else if (crc == EXPECTED_ROM_CRC32) {
                "CRC32 777AAC2F ✓ matches the US ROM"
            } else {
                "CRC32 %08X ✗ expected 777AAC2F".format(crc)
            }
            lines.append("ROM: ${romFile.absolutePath}\n")
            lines.append("${romFile.length()} bytes • $crcText\n")
        } else {
            lines.append("ROM: not installed yet\n")
        }

        // Assets patch: present and non-empty?
        if (bpsFile.exists() && bpsFile.length() > 0) {
            lines.append("Assets patch: $BPS_NAME, ${bpsFile.length()} bytes ✓\n")
        } else {
            lines.append("Assets patch: $BPS_NAME MISSING — reinstall the app\n")
        }

        // If the last run died at startup, the engine left the reason in
        // keeper_error.txt — show it and do NOT auto-start into another
        // black screen. The player can re-pick the ROM or tap Play to retry.
        val errorFile = File(filesDir, ERROR_NAME)
        val lastError = if (errorFile.exists()) {
            runCatching { errorFile.readText().trim().take(500).ifEmpty { null } }.getOrNull()
        } else {
            null
        }
        if (lastError != null) {
            errorFile.delete()
            lines.append("\nThe game could not start:\n$lastError\n")
            lines.append("Check the ROM is the US version, then pick it again or tap Play to try again.\n")
            statusText.text = lines.toString().trimEnd()
            playButton.isEnabled = romFile.exists() && romFile.length() > 0
            showBootLogTail()
            return
        }

        if (romFile.exists() && romFile.length() > 0) {
            lines.append("Ready to play.")
            statusText.text = lines.toString().trimEnd()
            playButton.isEnabled = true
            showBootLogTail()
            if (!intent.getBooleanExtra("stay", false) && !autoStartPending) {
                autoStartPending = true
                statusText.text = "${lines.toString().trimEnd()}\nStarting the game…"
                handler.postDelayed({ startGame() }, AUTO_START_DELAY_MS)
            }
        } else {
            lines.append("No ROM installed yet — choose your ROM file to begin.")
            statusText.text = lines.toString().trimEnd()
            showBootLogTail()
        }
    }

    /** Shows the tail of the engine's startup diary, if one exists. */
    private fun showBootLogTail() {
        val logFile = File(filesDir, BOOT_LOG_NAME)
        logText.text = if (logFile.exists()) {
            val tail = runCatching {
                logFile.readLines().takeLast(14).joinToString("\n")
            }.getOrNull().orEmpty()
            if (tail.isBlank()) "" else "Last run log:\n$tail"
        } else {
            ""
        }
    }

    private fun crc32Of(file: File): Long? {
        return runCatching {
            val crc = CRC32()
            FileInputStream(file).use { input ->
                val buf = ByteArray(65536)
                var n = input.read(buf)
                while (n >= 0) {
                    crc.update(buf, 0, n)
                    n = input.read(buf)
                }
            }
            crc.value
        }.getOrNull()
    }

    private fun installRom(uri: Uri) {
        statusText.text = "Checking ROM…"
        try {
            val bytes = readRomBytes(uri)
            if (bytes == null) {
                statusText.text = "Could not read that file. Try another file."
                return
            }
            val crc = CRC32().apply { update(bytes) }.value
            if (crc != EXPECTED_ROM_CRC32) {
                statusText.text = "That is not the US version of A Link to the Past.\n" +
                    "Expected CRC32 777AAC2F, got %08X.\n".format(crc) +
                    "Please pick the US ROM (zelda3.sfc)."
                return
            }
            FileOutputStream(File(filesDir, ROM_NAME)).use { it.write(bytes) }
            if (!prepareAssets()) return
            refreshStatus()
        } catch (e: Exception) {
            statusText.text = "Something went wrong reading that file: ${e.message}"
        }
    }

    /**
     * Reads the ROM bytes from a picked document. A .zip is unpacked (first
     * .sfc/.smc entry wins); anything else is read as-is. Detection is by
     * content (PK header), not by file name, because picker URIs often hide
     * the real name.
     */
    private fun readRomBytes(uri: Uri): ByteArray? {
        contentResolver.openInputStream(uri)?.use { input ->
            val raw = input.readBytes()
            if (raw.size >= 2 && raw[0] == 0x50.toByte() && raw[1] == 0x4B.toByte()) {
                ZipInputStream(raw.inputStream()).use { zip ->
                    var entry = zip.nextEntry
                    while (entry != null) {
                        val name = entry.name.lowercase()
                        if (!entry.isDirectory &&
                            (name.endsWith(".sfc") || name.endsWith(".smc"))
                        ) {
                            return stripHeader(zip.readBytes())
                        }
                        entry = zip.nextEntry
                    }
                }
                return null
            }
            return stripHeader(raw)
        }
        return null
    }

    private fun stripHeader(bytes: ByteArray): ByteArray {
        // Headered .smc dumps carry a 512-byte copier header; the CRC is for
        // the bare 1,048,576-byte image.
        return if (bytes.size % 1024 == 512) bytes.copyOfRange(512, bytes.size) else bytes
    }

    /** Copies the shipped assets patch + config into internal storage (first run only). */
    private fun prepareAssets(): Boolean {
        return try {
            File(filesDir, "saves").mkdirs()
            copyAssetIfMissing(BPS_NAME)
            copyAssetIfMissing(INI_NAME)
            // A missing or empty patch file would only surface later as a
            // native startup failure — catch it here, on this screen.
            val bps = File(filesDir, BPS_NAME)
            if (!bps.exists() || bps.length() == 0L) {
                statusText.text = "The game files inside the app are missing " +
                    "or empty (zelda3_assets.bps). Please reinstall the app."
                return false
            }
            true
        } catch (e: Exception) {
            statusText.text = "Could not prepare game files: ${e.message}"
            false
        }
    }

    private fun copyAssetIfMissing(name: String) {
        val out = File(filesDir, name)
        if (out.exists() && out.length() > 0) return
        assets.open(name).use { input ->
            FileOutputStream(out).use { output -> input.copyTo(output) }
        }
    }

    private fun startGame() {
        if (isFinishing || isDestroyed) return
        autoStartPending = false
        handler.removeCallbacksAndMessages(null)
        // A fresh launch supersedes any earlier startup error.
        File(filesDir, ERROR_NAME).delete()
        startActivity(Intent(this, GameActivity::class.java))
    }
}

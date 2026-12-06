package com.thekeeper.game

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import java.io.File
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
 * If the ROM is already installed, this screen goes straight to the game
 * (unless it was opened with the "stay" flag, e.g. from the in-game menu).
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
    }

    private lateinit var statusText: TextView
    private lateinit var playButton: Button

    private val pickRom = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri: Uri? ->
        if (uri != null) installRom(uri)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val layout = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_HORIZONTAL
            setPadding(48, 64, 48, 48)
        }
        val title = TextView(this).apply {
            text = "The Keeper"
            textSize = 32f
            gravity = Gravity.CENTER
        }
        val intro = TextView(this).apply {
            text = "A Link to the Past, rebuilt as Lakeview Keep.\n\n" +
                "To play, pick your own US copy of A Link to the Past " +
                "(zelda3.sfc). The ROM stays on your device — it is never " +
                "uploaded or shared. The game also needs the assets patch " +
                "that ships inside this app."
            textSize = 16f
            gravity = Gravity.CENTER
        }
        statusText = TextView(this).apply {
            textSize = 15f
            gravity = Gravity.CENTER
            setPadding(0, 24, 0, 24)
        }
        val chooseButton = Button(this).apply {
            text = "Choose ROM file"
            setOnClickListener { pickRom.launch(arrayOf("*/*")) }
        }
        playButton = Button(this).apply {
            text = "Play"
            isEnabled = false
            setOnClickListener { startGame() }
        }
        val about = TextView(this).apply {
            text = "The Keeper is a fan-made total conversion built on the " +
                "open-source zelda3 reimplementation (MIT), SDL2 and Opus. " +
                "The Legend of Zelda: A Link to the Past is © Nintendo; " +
                "bring your own legally obtained ROM."
            textSize = 12f
            gravity = Gravity.CENTER
            setPadding(0, 32, 0, 0)
        }
        layout.addView(title)
        layout.addView(intro)
        layout.addView(statusText)
        layout.addView(chooseButton)
        layout.addView(playButton)
        layout.addView(about)
        setContentView(ScrollView(this).apply { addView(layout) })

        val romFile = File(filesDir, ROM_NAME)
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
            statusText.text = "The game could not start:\n$lastError\n\n" +
                "Check the ROM is the US version, then pick it again " +
                "or tap Play to try again."
            playButton.isEnabled = romFile.exists() && romFile.length() > 0
        } else if (romFile.exists() && romFile.length() > 0) {
            statusText.text = "ROM found. Ready to play."
            playButton.isEnabled = true
            if (!intent.getBooleanExtra("stay", false)) {
                if (prepareAssets()) startGame()
            }
        } else {
            statusText.text = "No ROM installed yet — choose your ROM file to begin."
        }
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
            statusText.text = "ROM installed. Starting the game…"
            startGame()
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
        // A fresh launch supersedes any earlier startup error.
        File(filesDir, ERROR_NAME).delete()
        startActivity(Intent(this, GameActivity::class.java))
    }
}

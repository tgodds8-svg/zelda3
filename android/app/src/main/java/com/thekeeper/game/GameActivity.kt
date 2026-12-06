package com.thekeeper.game

import android.app.AlertDialog
import android.content.Intent
import android.content.pm.ActivityInfo
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.KeyEvent
import android.view.ViewGroup
import org.libsdl.app.SDLActivity

/**
 * The game screen. SDLActivity owns the SDL surface and the native thread;
 * this subclass only adds the touch-controls overlay, the Back-button menu,
 * and the save-on-pause behaviour.
 *
 * Saving: upstream main() never returns, so when Android kills the process
 * there is no clean exit for the engine's own autosave to run. Instead we
 * inject the engine's save-state shortcut (Shift+F1, slot 0 — see the
 * [KeyMap] Save line in zelda3.ini) whenever the activity pauses and from
 * the pause menu. With Autosave=1 in zelda3.ini the engine reloads slot 0
 * when the game next starts, so play resumes where it left off.
 */
class GameActivity : SDLActivity() {

    private lateinit var touchControls: TouchControlsView
    private val handler = Handler(Looper.getMainLooper())

    /** True once the native game thread has had a moment to start. */
    private var sdlStarted = false
    private var menuShowing = false

    override fun onCreate(savedInstanceState: Bundle?) {
        // Fixed landscape, set in code as well as the manifest. SDL
        // re-requests an orientation of its own when the window is
        // created (sensor landscape once the orientation hint is set in
        // main.c); both are landscape, so the game can never end up a
        // portrait window on a landscape display the way the 0.1.1
        // launcher did.
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
        super.onCreate(savedInstanceState)
        touchControls = TouchControlsView(this)
        touchControls.onMenuPressed = { showPauseMenu() }
        addContentView(
            touchControls,
            ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT,
            ),
        )
        // The native thread starts once the SDL surface is ready; do not
        // inject keys before then.
        handler.postDelayed({ sdlStarted = true }, 1500)
    }

    override fun onPause() {
        saveStateSlot1()
        super.onPause()
    }

    /**
     * Back (phone button/gesture, or a gamepad Back button) opens the pause
     * menu. Every other key — including all gamepad buttons — goes to SDL
     * untouched, so SDL's own controller path keeps working.
     */
    override fun onKeyDown(keyCode: Int, event: KeyEvent): Boolean {
        if (keyCode == KeyEvent.KEYCODE_BACK) {
            showPauseMenu()
            return true
        }
        return super.onKeyDown(keyCode, event)
    }

    /** Inject Shift+F1: the engine's save-state-1 shortcut (slot 0). */
    private fun saveStateSlot1() {
        if (!sdlStarted) return
        try {
            SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_SHIFT_LEFT)
            SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_F1)
            SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_F1)
            SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_SHIFT_LEFT)
        } catch (e: Exception) {
            // SDL not up yet; nothing to save.
        }
    }

    private fun showPauseMenu() {
        if (menuShowing || isFinishing) return
        menuShowing = true
        AlertDialog.Builder(this)
            .setTitle("The Keeper — paused")
            .setItems(arrayOf("Resume", "Save now", "Quit to menu")) { _, which ->
                menuShowing = false
                when (which) {
                    0 -> { /* Resume: nothing to do, the game never stopped. */ }
                    1 -> saveStateSlot1()
                    2 -> quitToLauncher()
                }
            }
            .setOnCancelListener { menuShowing = false }
            .show()
    }

    private fun quitToLauncher() {
        saveStateSlot1()
        handler.postDelayed({
            // main() never returns, so the native thread outlives the
            // activity. Ending the process is the only clean stop; progress
            // is already saved to slot 0 (Autosave reloads it next launch).
            // The launcher runs in its own process (:launcher), so this
            // kill can no longer take the launcher down with the game —
            // on 0.1.1 the two shared a process and quitting was a race
            // between the launcher starting and the process dying.
            // The kill is delayed a beat so the system has registered the
            // launcher launch first — it restarts the process for it.
            val intent = Intent(this, LauncherActivity::class.java).apply {
                putExtra("stay", true)
                addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP or Intent.FLAG_ACTIVITY_SINGLE_TOP)
            }
            startActivity(intent)
            finish()
            handler.postDelayed({
                android.os.Process.killProcess(android.os.Process.myPid())
            }, 300)
        }, 500)
    }
}

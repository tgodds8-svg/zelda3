package com.thekeeper.game

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.util.SparseArray
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import org.libsdl.app.SDLActivity

/**
 * On-screen touch controls drawn over the SDL surface.
 *
 * Every button injects a real key event into SDL via
 * SDLActivity.onNativeKeyDown/onNativeKeyUp, and the Android zelda3.ini
 * maps those keys to game actions ([KeyMap] Controls):
 *
 *   D-pad -> DPAD_UP/DOWN/LEFT/RIGHT (8-way, multi-touch)
 *   A -> X      B -> Z      X -> S      Y -> A
 *   L -> C      R -> V
 *   Start -> ENTER          Select -> Q
 *
 * Physical gamepads are NOT intercepted here — SDL's own controller path
 * handles them. Only the phone Back button is handled by GameActivity.
 */
class TouchControlsView(context: Context) : View(context) {

    /** Called when the on-screen Menu button is tapped. */
    var onMenuPressed: (() -> Unit)? = null

    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        alpha = 46
        style = Paint.Style.FILL
    }
    private val pressedPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        alpha = 110
        style = Paint.Style.FILL
    }
    private val strokePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        alpha = 110
        style = Paint.Style.STROKE
        strokeWidth = 3f
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        alpha = 210
        textSize = 46f
        textAlign = Paint.Align.CENTER
    }
    private val smallTextPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        alpha = 210
        textSize = 30f
        textAlign = Paint.Align.CENTER
    }

    private data class PadButton(
        val label: String,
        val keyCode: Int,
        /** Centre as a fraction of the view size. */
        val cxFrac: Float,
        val cyFrac: Float,
        /** Radius as a fraction of min(width, height). */
        val radiusFrac: Float,
        val small: Boolean = false,
        val isMenu: Boolean = false,
    )

    private val buttons = listOf(
        // A/B/X/Y diamond, bottom right.
        PadButton("A", KeyEvent.KEYCODE_X, 0.885f, 0.600f, 0.085f),
        PadButton("B", KeyEvent.KEYCODE_Z, 0.795f, 0.720f, 0.085f),
        PadButton("X", KeyEvent.KEYCODE_S, 0.795f, 0.480f, 0.085f),
        PadButton("Y", KeyEvent.KEYCODE_A, 0.705f, 0.600f, 0.085f),
        // Shoulders, top right.
        PadButton("L", KeyEvent.KEYCODE_C, 0.800f, 0.130f, 0.085f),
        PadButton("R", KeyEvent.KEYCODE_V, 0.910f, 0.130f, 0.085f),
        // Start / Select, top middle.
        PadButton("Start", KeyEvent.KEYCODE_ENTER, 0.620f, 0.130f, 0.070f, small = true),
        PadButton("Sel", KeyEvent.KEYCODE_Q, 0.520f, 0.130f, 0.070f, small = true),
        // Menu, top centre (opens the pause menu, no game key).
        PadButton("Menu", 0, 0.420f, 0.130f, 0.070f, small = true, isMenu = true),
    )

    // D-pad geometry, bottom left. Recomputed in onSizeChanged.
    private var dpadCx = 0f
    private var dpadCy = 0f
    private var dpadRadius = 0f

    // Pointer tracking: pointer id -> button index, and the D-pad pointer.
    private val pointerButtons = SparseArray<Int>()
    private var dpadPointerId = -1
    private var dpadActive = mutableSetOf<Int>()
    private val pressedButtons = mutableSetOf<Int>()

    init {
        setWillNotDraw(false)
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        val unit = minOf(w, h).toFloat()
        dpadCx = w * 0.115f
        dpadCy = h * 0.620f
        dpadRadius = unit * 0.240f
    }

    private fun hitTest(button: PadButton, x: Float, y: Float): Boolean {
        val bx = width * button.cxFrac
        val by = height * button.cyFrac
        val r = minOf(width, height).toFloat() * button.radiusFrac
        val dx = x - bx
        val dy = y - by
        return dx * dx + dy * dy <= r * r
    }

    /** Directions currently held for a touch at (x, y) relative to the D-pad. */
    private fun dpadDirections(x: Float, y: Float): Set<Int> {
        val dx = x - dpadCx
        val dy = y - dpadCy
        val r = dpadRadius
        if (r <= 0f || dx * dx + dy * dy > r * r) return emptySet()
        val out = mutableSetOf<Int>()
        if (dx > r * 0.35f) out += KeyEvent.KEYCODE_DPAD_RIGHT
        else if (dx < -r * 0.35f) out += KeyEvent.KEYCODE_DPAD_LEFT
        if (dy > r * 0.35f) out += KeyEvent.KEYCODE_DPAD_DOWN
        else if (dy < -r * 0.35f) out += KeyEvent.KEYCODE_DPAD_UP
        return out
    }

    private fun pressKey(keyCode: Int) {
        try {
            SDLActivity.onNativeKeyDown(keyCode)
        } catch (e: Exception) {
            // SDL not up yet; nothing to press.
        }
    }

    private fun releaseKey(keyCode: Int) {
        try {
            SDLActivity.onNativeKeyUp(keyCode)
        } catch (e: Exception) {
            // SDL not up yet; nothing to release.
        }
    }

    private fun pressAt(id: Int, x: Float, y: Float) {
        val dx = x - dpadCx
        val dy = y - dpadCy
        if (dx * dx + dy * dy <= dpadRadius * dpadRadius) {
            // One finger owns the D-pad; extra fingers on it are ignored.
            if (dpadPointerId != -1) return
            dpadPointerId = id
            updateDpad(x, y)
            return
        }
        for (i in buttons.indices) {
            val button = buttons[i]
            if (hitTest(button, x, y)) {
                if (button.isMenu) {
                    onMenuPressed?.invoke()
                    return
                }
                pointerButtons.put(id, i)
                if (i !in pressedButtons) {
                    pressedButtons += i
                    pressKey(button.keyCode)
                }
                invalidate()
                return
            }
        }
    }

    private fun updateDpad(x: Float, y: Float) {
        val wanted = dpadDirections(x, y)
        for (keyCode in dpadActive - wanted) releaseKey(keyCode)
        for (keyCode in wanted - dpadActive) pressKey(keyCode)
        dpadActive = wanted.toMutableSet()
        invalidate()
    }

    private fun releasePointer(id: Int) {
        if (id == dpadPointerId) {
            for (keyCode in dpadActive) releaseKey(keyCode)
            dpadActive = mutableSetOf()
            dpadPointerId = -1
            invalidate()
            return
        }
        val buttonIndex = pointerButtons.get(id, -1)
        if (buttonIndex >= 0) {
            pointerButtons.delete(id)
            // Only release the key once no finger is still holding the button.
            var stillHeld = false
            for (j in 0 until pointerButtons.size()) {
                if (pointerButtons.valueAt(j) == buttonIndex) stillHeld = true
            }
            if (!stillHeld) {
                pressedButtons -= buttonIndex
                releaseKey(buttons[buttonIndex].keyCode)
            }
            invalidate()
        }
    }

    private fun releaseAll() {
        for (keyCode in dpadActive) releaseKey(keyCode)
        dpadActive = mutableSetOf()
        dpadPointerId = -1
        for (i in 0 until pointerButtons.size()) {
            val buttonIndex = pointerButtons.valueAt(i)
            if (buttonIndex >= 0) releaseKey(buttons[buttonIndex].keyCode)
        }
        pointerButtons.clear()
        pressedButtons.clear()
        invalidate()
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val index = event.actionIndex
                pressAt(event.getPointerId(index), event.getX(index), event.getY(index))
            }
            MotionEvent.ACTION_MOVE -> {
                for (i in 0 until event.pointerCount) {
                    val id = event.getPointerId(i)
                    val x = event.getX(i)
                    val y = event.getY(i)
                    if (id == dpadPointerId) {
                        updateDpad(x, y)
                    } else {
                        val buttonIndex = pointerButtons.get(id, -1)
                        if (buttonIndex >= 0 && !hitTest(buttons[buttonIndex], x, y)) {
                            releasePointer(id)
                        }
                    }
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                releasePointer(event.getPointerId(event.actionIndex))
            }
            MotionEvent.ACTION_CANCEL -> releaseAll()
        }
        return true
    }

    private fun drawTriangle(canvas: Canvas, cx: Float, cy: Float, size: Float, angleDeg: Float) {
        val path = Path()
        val rad = Math.toRadians(angleDeg.toDouble())
        // Triangle pointing up, rotated by angleDeg.
        val points = arrayOf(
            Pair(0f, -size),
            Pair(-size * 0.7f, size * 0.7f),
            Pair(size * 0.7f, size * 0.7f),
        )
        val cos = Math.cos(rad).toFloat()
        val sin = Math.sin(rad).toFloat()
        for ((k, point) in points.withIndex()) {
            val rx = point.first * cos - point.second * sin + cx
            val ry = point.first * sin + point.second * cos + cy
            if (k == 0) path.moveTo(rx, ry) else path.lineTo(rx, ry)
        }
        path.close()
        canvas.drawPath(path, fillPaint)
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val unit = minOf(width, height).toFloat()

        // D-pad base.
        canvas.drawCircle(dpadCx, dpadCy, dpadRadius, if (dpadActive.isEmpty()) fillPaint else pressedPaint)
        canvas.drawCircle(dpadCx, dpadCy, dpadRadius, strokePaint)
        val arrow = dpadRadius * 0.42f
        val arrowSize = unit * 0.030f
        drawTriangle(canvas, dpadCx, dpadCy - arrow, arrowSize, 0f)
        drawTriangle(canvas, dpadCx, dpadCy + arrow, arrowSize, 180f)
        drawTriangle(canvas, dpadCx - arrow, dpadCy, arrowSize, 270f)
        drawTriangle(canvas, dpadCx + arrow, dpadCy, arrowSize, 90f)

        // Buttons.
        for (i in buttons.indices) {
            val button = buttons[i]
            val bx = width * button.cxFrac
            val by = height * button.cyFrac
            val r = unit * button.radiusFrac
            val paint = if (i in pressedButtons) pressedPaint else fillPaint
            canvas.drawCircle(bx, by, r, paint)
            canvas.drawCircle(bx, by, r, strokePaint)
            val tp = if (button.small) smallTextPaint else textPaint
            canvas.drawText(button.label, bx, by + tp.textSize * 0.35f, tp)
        }
    }
}

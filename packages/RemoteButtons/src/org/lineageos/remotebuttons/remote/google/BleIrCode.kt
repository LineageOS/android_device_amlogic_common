/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.remotebuttons.remote.google

import java.io.ByteArrayOutputStream
import kotlin.math.roundToLong

/**
 * Encodes IR codes for the IR_CODE characteristic of Google TV remotes, as the stock TVAxel app
 * does (`com.google.android.tv.axel`, the class that IrKeySetImpl's codes pass through). All values
 * are big-endian.
 *
 * Plain code:
 * ```
 * u8  flags      1 = has a once sequence, + 2 = has a repeat sequence
 * u8  type       0x21 = modulated (Pronto 0000), 0x64 = unmodulated (Pronto 0100)
 * u16 carrier    in 100 Hz units
 * u16 onceCount  pairs, only with a once sequence
 * u16 repeatCount pairs, only with a repeat sequence
 * u16 repeatSum  only with a repeat sequence and no once sequence: sum of its durations
 * u16 durations  once, then repeat, in carrier cycles (as in Pronto)
 * ```
 *
 * Alternating code (two repeat-only codes the button switches between, such as RC5 toggles):
 * ```
 * u8  4, u8 type, u16 carrier, u16 pairs of A, u16 pairs of B, durations of A, durations of B
 * ```
 *
 * A key without a code is the single byte 0.
 */
object BleIrCode {
    private const val FLAG_ONCE = 1
    private const val FLAG_REPEAT = 2
    private const val FLAG_ALTERNATING = 4
    private const val TYPE_MODULATED = 0x21
    private const val TYPE_UNMODULATED = 0x64

    /** A key that is programmed but sends nothing. */
    val NONE: ByteArray
        get() = byteArrayOf(0)

    /**
     * Encodes a code as IRDB delivers it: Pronto hex in [code], and either the alternate code in
     * [alternate] or both in [code] separated by a comma.
     */
    fun encode(code: String?, alternate: String? = null): ByteArray {
        if (!alternate.isNullOrEmpty()) {
            requireNotNull(code) { "Alternate code without a code" }
            return encodeAlternating(ProntoCode.parse(code), ProntoCode.parse(alternate))
        }
        if (code.isNullOrEmpty()) return NONE
        val comma = code.indexOf(',')
        if (comma >= 0) {
            return encodeAlternating(
                ProntoCode.parse(code.substring(0, comma)),
                ProntoCode.parse(code.substring(comma + 1)),
            )
        }
        return encode(ProntoCode.parse(code))
    }

    fun encode(code: ProntoCode): ByteArray {
        val oncePairs = code.once.size / 2
        val repeatPairs = code.repeat.size / 2
        return ByteArrayOutputStream().apply {
                write(
                    (if (oncePairs > 0) FLAG_ONCE else 0) or
                        (if (repeatPairs > 0) FLAG_REPEAT else 0)
                )
                write(typeOf(code))
                u16(carrierOf(code))
                if (oncePairs > 0) u16(oncePairs)
                if (repeatPairs > 0) {
                    u16(repeatPairs)
                    // Truncated to 16 bits, as the stock app's short arithmetic does
                    if (oncePairs == 0) u16(code.repeat.sum())
                }
                code.once.forEach { u16(it) }
                code.repeat.forEach { u16(it) }
            }
            .toByteArray()
    }

    /** Encodes two codes the button alternates between; both must be repeat-only. */
    fun encodeAlternating(a: ProntoCode, b: ProntoCode): ByteArray {
        require(a.once.isEmpty() && b.once.isEmpty()) { "Alternating codes must be repeat-only" }
        require(a.modulated == b.modulated) { "Alternating codes must have the same type" }
        return ByteArrayOutputStream().apply {
                write(FLAG_ALTERNATING)
                write(typeOf(a))
                u16(carrierOf(a))
                u16(a.repeat.size / 2)
                u16(b.repeat.size / 2)
                a.repeat.forEach { u16(it) }
                b.repeat.forEach { u16(it) }
            }
            .toByteArray()
    }

    /** The carrier in 100 Hz units, rounded like the stock app. */
    fun carrierOf(code: ProntoCode): Int = (code.frequencyHz / 100.0).roundToLong().toInt()

    private fun typeOf(code: ProntoCode) = if (code.modulated) TYPE_MODULATED else TYPE_UNMODULATED

    private fun ByteArrayOutputStream.u16(value: Int) {
        write(value shr 8 and 0xFF)
        write(value and 0xFF)
    }
}

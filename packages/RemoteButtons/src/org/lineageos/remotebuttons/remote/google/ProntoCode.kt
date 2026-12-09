/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.remotebuttons.remote.google

/**
 * A raw ("learned") Pronto hex code: `TYPE FREQ ONCE REPEAT` followed by the burst pairs of the
 * once sequence, then of the repeat sequence. Durations are counted in carrier cycles.
 *
 * Only types `0000` (modulated) and `0100` (unmodulated) exist as raw codes, and they are all
 * Google remotes accept.
 *
 * @param frequencyWord Pronto's carrier word: the carrier period in units of [PRONTO_CLOCK_US].
 * @param once Durations of the once sequence, mark first; always an even count.
 * @param repeat Durations of the repeat sequence, mark first; always an even count.
 */
data class ProntoCode(
    val modulated: Boolean,
    val frequencyWord: Int,
    val once: List<Int>,
    val repeat: List<Int>,
) {
    init {
        require(frequencyWord in 1..0xFFFF) { "Invalid frequency word $frequencyWord" }
        require(once.size % 2 == 0 && repeat.size % 2 == 0) { "Durations must come in pairs" }
        require((once + repeat).all { it in 0..0xFFFF }) { "Duration out of range" }
    }

    /** Carrier frequency in Hz; for unmodulated codes the clock the durations are counted in. */
    val frequencyHz: Double
        get() = 1_000_000.0 / (frequencyWord * PRONTO_CLOCK_US)

    override fun toString() =
        (listOf(if (modulated) TYPE_MODULATED else TYPE_UNMODULATED, frequencyWord) +
                (once.size / 2) +
                (repeat.size / 2) +
                once +
                repeat)
            .joinToString(" ") { "%04X".format(it) }

    companion object {
        /** Length of one Pronto clock tick, in microseconds. */
        const val PRONTO_CLOCK_US = 0.241246

        const val TYPE_MODULATED = 0x0000
        const val TYPE_UNMODULATED = 0x0100

        /**
         * Parses a Pronto hex string. Words beyond the declared sequences are ignored, as TVAxel
         * does.
         */
        fun parse(text: String): ProntoCode {
            val words =
                text.trim().split(Regex("\\s+")).map {
                    require(it.length <= 4) { "Invalid Pronto word '$it'" }
                    requireNotNull(it.toIntOrNull(16)) { "Invalid Pronto word '$it'" }
                }
            require(words.size >= 4) { "Pronto code too short" }
            val type = words[0]
            require(type == TYPE_MODULATED || type == TYPE_UNMODULATED) {
                "Unsupported Pronto type %04X".format(type)
            }
            val onceEnd = 4 + 2 * words[2]
            val repeatEnd = onceEnd + 2 * words[3]
            require(words.size >= repeatEnd) { "Pronto code shorter than its declared sequences" }
            return ProntoCode(
                modulated = type == TYPE_MODULATED,
                frequencyWord = words[1],
                once = words.subList(4, onceEnd),
                repeat = words.subList(onceEnd, repeatEnd),
            )
        }
    }
}

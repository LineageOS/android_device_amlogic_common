/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.remotebuttons.remote.google

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertThrows
import org.junit.Test

/** Expected bytes come from a direct port of the stock TVAxel encoder. */
class BleIrCodeTest {

    private fun hex(s: String) =
        ByteArray(s.length / 2) { s.substring(it * 2, it * 2 + 2).toInt(16).toByte() }

    private fun assertEncodes(expected: String, code: String?, alternate: String? = null) =
        assertArrayEquals(hex(expected), BleIrCode.encode(code, alternate))

    @Test
    fun carrier() {
        assertEquals(380, BleIrCode.carrierOf(ProntoCode.parse("0000 006D 0000 0000")))
        assertEquals(360, BleIrCode.carrierOf(ProntoCode.parse("0000 0073 0000 0000")))
        assertEquals(367, BleIrCode.carrierOf(ProntoCode.parse("0000 0071 0000 0000")))
    }

    @Test
    fun onceAndRepeat() =
        assertEncodes(
            "0321017c00020001015700ac0015001601570055",
            "0000 006D 0002 0001 0157 00AC 0015 0016 0157 0055",
        )

    @Test
    fun onceOnly() =
        assertEncodes("0121016800020060001800300018", "0000 0073 0002 0000 0060 0018 0030 0018")

    @Test
    fun repeatOnlyCarriesItsLength() =
        assertEncodes("0221016f000204a80060001800180418", "0000 0071 0000 0002 0060 0018 0018 0418")

    @Test
    fun unmodulated() = assertEncodes("0164017c000100100020", "0100 006D 0001 0000 0010 0020")

    @Test fun noSequences() = assertEncodes("0021017c", "0000 006D 0000 0000")

    @Test
    fun alternateField() =
        assertEncodes(
            "0421016800010002002000400020002000400040",
            "0000 0073 0000 0001 0020 0040",
            "0000 0073 0000 0002 0020 0020 0040 0040",
        )

    @Test
    fun alternateAfterComma() =
        assertEncodes(
            "04210168000100010020004000400020",
            "0000 0073 0000 0001 0020 0040,0000 0073 0000 0001 0040 0020",
        )

    @Test
    fun noCode() {
        assertEncodes("00", null)
        assertEncodes("00", "")
    }

    @Test
    fun extraWordsAreIgnored() =
        assertEncodes("0121016800020060001800300018", "0000 0073 0002 0000 0060 0018 0030 0018 0001")

    @Test
    fun rejectsInvalidCodes() {
        listOf(
                "0000 006D 0002 0000 0157 00AC", // shorter than declared
                "5000 006D 0000 0000", // not a raw code
                "0000 0000 0000 0000", // no frequency
                "0000 006D 00",
                "0000 006D 0000 000G",
            )
            .forEach { code ->
                assertThrows(IllegalArgumentException::class.java) { BleIrCode.encode(code) }
            }
        // Alternating codes must be repeat-only
        assertThrows(IllegalArgumentException::class.java) {
            BleIrCode.encode("0000 0073 0001 0000 0020 0040,0000 0073 0000 0001 0040 0020")
        }
    }

    @Test
    fun prontoRoundTrip() {
        val text = "0000 006D 0002 0001 0157 00AC 0015 0016 0157 0055"
        assertEquals(text, ProntoCode.parse(text).toString())
    }
}

/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.remotebuttons.remote.google

import android.content.Context
import android.util.Log
import android.view.KeyEvent
import java.nio.ByteBuffer
import java.util.UUID
import org.lineageos.remotebuttons.database.BundledIrDatabase
import org.lineageos.remotebuttons.ir.CodeSet
import org.lineageos.remotebuttons.ir.IrCode
import org.lineageos.remotebuttons.ir.IrKey
import org.lineageos.remotebuttons.remote.GattSession
import org.lineageos.remotebuttons.remote.RemoteProgrammer

/**
 * Google TV remotes (Ohsung "IR over BLE", such as the Chromecast with Google TV's), programmed as
 * the stock TVAxel app does.
 *
 * A programming session is START, then for each key in ascending key code order its key code and
 * IR code (see [BleIrCode]), then FINISH; a successful FINISH means the keys are programmed. Keys
 * left out of a session go back to Bluetooth HID, so an empty session clears the remote.
 */
class GoogleRemoteProgrammer : RemoteProgrammer {

    /** Declared in the app's manifest, see [RemoteProgrammer]. */
    class Factory : RemoteProgrammer.Factory {
        override val serviceUuid: UUID = SERVICE

        override fun supports(session: GattSession): Boolean {
            val service = session.service(SERVICE) ?: return false
            return listOf(PROG_CONTROL, KEY_ID, CODE).all { service.getCharacteristic(it) != null }
        }

        override fun create() = GoogleRemoteProgrammer()

        override fun database(context: Context) = BundledIrDatabase.get(context, DATABASE)
    }

    override val keys = setOf(IrKey.POWER, IrKey.VOLUME_UP, IrKey.VOLUME_DOWN, IrKey.INPUT)

    override fun supports(codeSet: CodeSet) =
        codeSet.keys.values.all { code ->
            code is IrCode.Raw &&
                code.format == RAW_FORMAT &&
                runCatching { BleIrCode.encode(code.data) }.isSuccess
        }

    override suspend fun program(session: GattSession, codeSet: CodeSet) =
        program(
            session,
            codeSet.keys.mapValues { (_, code) -> BleIrCode.encode((code as IrCode.Raw).data) },
        )

    override suspend fun clear(session: GattSession) = program(session, emptyMap())

    /** Programs [codes]; all other keys send Bluetooth. */
    private suspend fun program(session: GattSession, codes: Map<IrKey, ByteArray>) {
        val service = checkNotNull(session.service(SERVICE)) { "Remote has no IR service" }
        fun characteristic(uuid: UUID) =
            checkNotNull(service.getCharacteristic(uuid)) { "Remote lacks $uuid" }
        val control = characteristic(PROG_CONTROL)
        val keyId = characteristic(KEY_ID)
        val code = characteristic(CODE)
        session.write(control, byteArrayOf(START))
        for ((key, value) in codes.entries.sortedBy { it.key.keyCode }) {
            Log.d(TAG, "Programming $key: ${value.joinToString("") { "%02x".format(it) }}")
            session.write(keyId, u16(key.keyCode))
            // The remote joins consecutive writes; stay within the ATT value limit per write.
            value.asList().chunked(MAX_WRITE).forEach { session.write(code, it.toByteArray()) }
        }
        session.write(control, byteArrayOf(FINISH))
    }

    companion object {
        private const val TAG = "GoogleRemoteProgrammer"

        /** [IrCode.Raw.format] of Pronto hex codes; "A,B" alternates between A and B. */
        const val RAW_FORMAT = "pronto"

        val SERVICE: UUID = UUID.fromString("d343bfc0-5a21-4f05-bc7d-af01f617b664")
        private val PROG_CONTROL = UUID.fromString("d343bfc1-5a21-4f05-bc7d-af01f617b664")
        private val KEY_ID = UUID.fromString("d343bfc2-5a21-4f05-bc7d-af01f617b664")
        private val CODE = UUID.fromString("d343bfc3-5a21-4f05-bc7d-af01f617b664")

        private const val START: Byte = 1
        private const val FINISH: Byte = 0
        private const val MAX_WRITE = 512

        /**
         * The Xiaomi database converted to Pronto by tools/xiaomi_ir_to_pronto.py, with input
         * buttons from the stock Xiaomi database it was made from.
         */
        private val DATABASE =
            BundledIrDatabase.Spec(
                asset = "google_ir.sqlite",
                version = 2,
                format = RAW_FORMAT,
                idPrefix = "xiaomi",
            )

        /** The Android key code that identifies a button to the remote. */
        private val IrKey.keyCode
            get() =
                when (this) {
                    IrKey.POWER -> KeyEvent.KEYCODE_POWER
                    IrKey.VOLUME_UP -> KeyEvent.KEYCODE_VOLUME_UP
                    IrKey.VOLUME_DOWN -> KeyEvent.KEYCODE_VOLUME_DOWN
                    IrKey.INPUT -> KeyEvent.KEYCODE_TV_INPUT
                }

        private fun u16(value: Int) = ByteBuffer.allocate(2).putShort(value.toShort()).array()
    }
}

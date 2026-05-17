// sysex.js - Akai S3000XL SysEx builder for Max For Live
//
// Receives messages like `cutoff 42` and emits a full SysEx list to outlet 0
// and a human-readable hex string to outlet 1.
//
// Also accepts `channel N`, `program N`, and `keygroup N` to set the
// current target (all are stateful and remembered across calls).
//
// Byte layout per S2800/S3000/S3200 SysEx spec (S3000XL uses the same):
//   Header (12 bytes):
//     F0 47 ch <op> 48 PL PH KG OL OH 01 00
//   Then the data, where each logical data byte is "nibbled" -- split
//   into two message bytes: low nibble first, then high nibble. So a
//   one-byte parameter becomes 2 wire bytes (DL DH), giving a total
//   message length of 15 bytes:
//     F0 47 ch <op> 48 PL PH KG OL OH 01 00 DL DH F7
//
//   <op> = 0x28 for program-header SET, 0x2A for keygroup-header SET
//   KG   = keygroup number (opcode 0x2A) or 0x00 (opcode 0x28)
//   PL/PH = program number LSB/MSB (14-bit)
//   OL/OH = byte offset LSB/MSB  (14-bit)
//   01 00 = number of *source* data bytes, 14-bit LSB/MSB (1 here)
//   DL/DH = the one data byte, nibbled (v & 0x0F, then (v >> 4) & 0x0F)
//
// Signed parameters are encoded as 8-bit two's complement (so -1 = 0xFF,
// -50 = 0xCE, +50 = 0x32) and then nibbled like any other byte.
//
// Verify opcodes and offsets against Appendix 6 of the S3000XL Operator's
// Manual or the S2800/S3000/S3200 SysEx spec (title: "MIDI System Exclusive
// Extensions"). The message frame itself is standard; offsets occasionally
// drift one byte between OS revisions.

autowatch = 1;
inlets = 1;
outlets = 2;

// Target state (updated by `channel`, `program`, `keygroup` messages)
var channel  = 0;   // 0..15  -- SysEx exclusive channel (typically = MIDI basic channel - 1)
var program  = 0;   // 0..16383 -- program number (14-bit)
var keygroup = 0;   // 0..99  -- keygroup within the program

// Parameter table: must mirror the Python PARAMS list.
// Each entry: [opcode, offset, is_keygroup, signed]
//
// Keygroup header fields (opcode 0x2A):
//   7   FILFRQ     filter cutoff (0-99)
//   12  ATTAK1     amp envelope attack (0-99)
//   13  DECAY1     amp envelope decay (0-99)
//   14  SUSTN1     amp envelope sustain (0-99)
//   15  RELSE1     amp envelope release (0-99)
//   20  ATTAK2     filter envelope attack (0-99)
//   21  DECAY2     filter envelope decay (0-99)
//   22  SUSTN2     filter envelope sustain (0-99)
//   23  RELSE2     filter envelope release (0-99)
//   149 FILQ       filter resonance (0-15; S3000XL extension)
//   151 MODVFILT1  mod source 1 -> filter amount, signed -50..+50
//                  (requires MODSFILT1 (program offset 84) set to 10 = Env2
//                   on the sampler to route filter-env -> filter)
// Program header fields (opcode 0x28):
//   33  LFORAT  LFO1 rate (0-99)
//   34  LFODEP  LFO1 depth (0-99)
var params = {
    "cutoff":        [0x2A,   7, true,  false],
    "resonance":     [0x2A, 149, true,  false],
    "flt_depth":     [0x2A, 151, true,  true],
    "amp_attack":    [0x2A,  12, true,  false],
    "amp_decay":     [0x2A,  13, true,  false],
    "amp_sustain":   [0x2A,  14, true,  false],
    "amp_release":   [0x2A,  15, true,  false],
    "flt_attack":    [0x2A,  20, true,  false],
    "flt_decay":     [0x2A,  21, true,  false],
    "flt_sustain":   [0x2A,  22, true,  false],
    "flt_release":   [0x2A,  23, true,  false],
    "lfo_rate":      [0x28,  33, false, false],
    "lfo_depth":     [0x28,  34, false, false]
};

function clamp(v, lo, hi) { return Math.max(lo, Math.min(hi, v)); }

function anything() {
    var name = messagename;
    var value = (arguments.length > 0) ? Math.round(arguments[0]) : 0;

    if (name === "channel")  { channel  = clamp(value, 0, 15);    return; }
    if (name === "program")  { program  = clamp(value, 0, 16383); return; }
    if (name === "keygroup") { keygroup = clamp(value, 0, 99);    return; }

    var p = params[name];
    if (!p) {
        post("[sysex.js] unknown parameter: " + name + "\n");
        return;
    }
    var opcode   = p[0];
    var offset   = p[1];
    var isKg     = p[2];
    var signed   = p[3];

    // Signed values: encode as 8-bit two's complement.
    //   -50 -> 0xCE, -1 -> 0xFF, 0 -> 0x00, +50 -> 0x32
    // Unsigned values: just clamp to an 8-bit positive number.
    var v = value;
    if (signed) {
        v = clamp(v, -128, 127);
        if (v < 0) v = 256 + v;
    } else {
        v = clamp(v, 0, 255);
    }

    // Nibble the one data byte: low nibble first, then high nibble.
    var v_lo = v & 0x0F;
    var v_hi = (v >> 4) & 0x0F;

    var prog_lo = program & 0x7F;
    var prog_hi = (program >> 7) & 0x7F;
    var off_lo  = offset & 0x7F;
    var off_hi  = (offset >> 7) & 0x7F;

    var msg;
    if (isKg) {
        msg = [0xF0, 0x47, channel, opcode, 0x48,
               prog_lo, prog_hi, keygroup,
               off_lo, off_hi,
               0x01, 0x00,
               v_lo, v_hi,
               0xF7];
    } else {
        msg = [0xF0, 0x47, channel, opcode, 0x48,
               prog_lo, prog_hi, 0x00,
               off_lo, off_hi,
               0x01, 0x00,
               v_lo, v_hi,
               0xF7];
    }

    outlet(0, msg);

    var hex = "";
    for (var i = 0; i < msg.length; i++) {
        var h = msg[i].toString(16).toUpperCase();
        if (h.length < 2) h = "0" + h;
        hex += (i > 0 ? " " : "") + h;
    }
    outlet(1, hex);
}

function bang() { /* no-op */ }

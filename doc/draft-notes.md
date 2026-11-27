# Notes on draft-ietf-avtcore-rtp-apv-01

Draft dated 26 February 2026, expired 30 August 2026, WG document in
AVTCORE. Bitstream references are to RFC 9924. Candidates for feedback to
the authors and the AVTCORE list.

## Payload header

1. **Single-payload AU in simple mode.** Section 5.5 requires PT = 01b
   (last) when one packet carries an entire frame. PT cannot express
   "first and last" (11b is reserved), so receivers must use the marker
   bit to detect the AU start. The text should say so, or assign 11b.
2. **Frame versus AU.** The same rule speaks of an "entire frame" in
   simple mode, but simple-mode PT and FC are defined per AU, and an AU
   can carry several frames.
3. **Low-delay FC scope.** FC counts payloads "from a same tile data". The
   counter value for payloads carrying the AU size, PBU header, frame
   header, AU information, metadata or filler PBUs is not specified.
4. **Low-delay PT for the first payload.** The first payload starts with
   `au_size` and contains the first PBU and, per section 5.3, possibly the
   first `tile_size`. Which PT value applies is not stated.

## Packetization rules

5. **Signature missing.** RFC 9924 section 5.3.1 starts `access_unit()`
   with the 32-bit signature `aPv1`. Figures 4 and 5 and section 5.3 go
   from AU size directly to PBU. The "PBU immediately following the field
   indicating the size of AU" in section 5.3 actually follows the
   signature.
6. **PBU boundary definition.** Figure 2 includes the PBU size in the
   PBU; RFC 9924 places `pbu_size` in `access_unit()`, outside `pbu()`.
   Section 5.3 should state that "first byte of a PBU" means the first
   byte of `pbu_size`.
7. **Field name.** Section 5.3 uses `tile_size_minus1`; RFC 9924 section
   5.3.4 defines `tile_size`.
8. **Repeated frame header length.** With H = 1 the receiver finds the
   copy after the tile data, but the frame header is variable length
   (colour description, quantisation matrix, `tile_size_in_fh`). The
   draft does not say whether the copy may be truncated or must be
   complete.

## Media type and SDP

9. **Baseline profile value.** Section 6.1.1 infers profile-id 33
   (Baseline); the SDP example uses `profile-id=30` and calls it
   baseline.
10. **level-id text.** The level-id definition says "more than one value of
    profile_idc field"; it should read `level_idc`.
11. **band-id in fmtp.** Section 6.2.1 lists only profile-id and level-id
    for the fmtp line; the example also carries band-id.
12. **fmtp formatting.** The example `profile-id=30; level-id=153;
    band-id=0;` has spaces and a trailing semicolon; the expected
    formatting should be stated or the example normalised.
13. **Placeholders.** Section 6.1 still contains "RFC XXXX" and "Please
    refer RFC on APV".

## Limits

14. **FC range.** FC is 16 bits, which caps an AU at 65536 payloads in
    simple mode, about 78 MB at 1200-byte payloads. Worth stating as a
    limit for high levels and bands.

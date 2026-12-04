; ORCHMIDI 0.3 - replacement playback backend, TRS-80 Model III
; Copyright 2026 project contributors. Original Orchestra-90 by Jon Bokelman.
; Build using build.py with the exact original orch90.cmd (not distributed).
; Uses RAM 5400h-58FEh, formerly five waveform pages. 58FFh is config.
; Native compiler finalization patched to skip waveform generation.
; Native PLAY entry at 6B10h patched to JP midi_play; editor remains intact.
; PICOOTG v0.4 live mode, 19200 8N1, GM1 channels 1-5, configurable program table.
; IRQ state deliberately unchanged (native playback runs DI).
; All addresses/format inferred from supplied CMD; physical test required.

        ORG 5400h
midi_play:
        CALL 6A46h             ; native part selector (A = requested part)
        JP NZ,6A9Dh            ; original missing-part error
        LD HL,(6B16h)          ; selected part header, set by selector
        LD (part_ptr),HL
        LD A,16
        LD (heartbeat),A
        XOR A
        LD HL,active_notes
        LD B,5
clear_notes:
        LD (HL),A
        INC HL
        DJNZ clear_notes
        OUT (0E8h),A           ; stock Model III UART initialization
        LD A,0FFh              ; 19200 baud both ways
        OUT (0E9h),A
        LD A,06Fh              ; 8N1, shared Pico interface
        OUT (0EAh),A
        LD A,(67B1h)           ; compiler's runtime record stride: 4,5,6
        CP 4
        JP C,invalid_score     ; no live session opened yet
        CP 7
        JP NC,invalid_score
        DEC A
        LD (voice_count),A
        SUB 3
        ADD A,A
        ADD A,A
        ADD A,15              ; 15/19/23 inner iterations = 255/319/383 T
        LD (wait_count+1),A    ; self-modifying immediate, private RAM
        LD A,58h               ; open shared live MIDI session
        CALL tx
        CALL programs

next_part:
        CALL check_break
        LD HL,(part_ptr)
        LD A,H
        OR L
        JP Z,finished
        LD DE,11               ; validate entire 12-byte header
        CALL check_span
        LD E,(HL)              ; linked next part
        INC HL
        LD D,(HL)
        LD (part_ptr),DE       ; retain next header for part_done
        LD A,D
        OR E
        JR Z,next_ok
        PUSH HL
        DEC HL
        EX DE,HL
        OR A
        SBC HL,DE             ; next header must advance
        POP HL
        JP C,bad_score
        JP Z,bad_score
next_ok:
        LD DE,7                ; currently at header+1 -> +8
        ADD HL,DE
        LD A,(HL)              ; duration multiplier (N)
        OR A
        JP Z,bad_score
        CP 17
        JP NC,bad_score
        LD (unit),A
        INC HL
        LD A,(HL)              ; original tempo / 2 (table index)
        OR A
        JP Z,bad_score
        CP 128
        JP NC,bad_score
        PUSH HL
        LD L,A
        LD H,5Bh
        LD A,(HL)              ; native tempo table adjusted for CPU/voices
        POP HL
        OR A
        JP Z,bad_score
        LD (tempo),A
        INC HL
        LD E,(HL)              ; pointer to note list (may be a repeat)
        INC HL
        LD D,(HL)
        EX DE,HL              ; HL = record cursor, preserved by wait_duration

next_event:
        CALL check_break
        LD DE,0
        CALL check_span
        LD A,(HL)              ; duration FF = end of this note list
        CP 0FFh
        JR Z,part_done
        OR A
        JP Z,bad_score
        LD (duration),A
        LD A,(voice_count)
        LD E,A
        LD D,0
        CALL check_span        ; validate whole record before any MIDI output
        INC HL                 ; first pitch byte
        EX DE,HL               ; DE = score cursor, HL = active-note cursor
        LD HL,active_notes
        LD A,(voice_count)
        LD C,A                 ; number of pitches remaining
        LD B,5                 ; 5..1 maps to GM channels 1..5
read_pitch:
        LD A,(DE)
        INC DE
        SUB 38h                ; zero = rest, below 38h = percussion
        JR C,rest_pitch
        JR Z,rest_pitch
        CP 144                 ; valid pitch index 1..71
        JR NC,rest_pitch
        SRL A
        JR C,rest_pitch        ; oscillator table indices must be even
        ADD A,11               ; inferred pitch: index 49 = MIDI 60
        JR compare_pitch
rest_pitch:
        XOR A
compare_pitch:
        CP (HL)
        JR Z,voice_next        ; legato: same pitch stays active
        PUSH AF                ; save decoded new pitch across note-off
        LD A,(HL)
        OR A
        CALL NZ,note_off
        POP AF
        LD (HL),A              ; exactly one tracked note per voice
        OR A
        CALL NZ,note_on
voice_next:
        INC HL
        DEC B
        DEC C
        JR NZ,read_pitch
        EX DE,HL               ; restore record cursor for next iteration
        CALL wait_duration
        JP next_event
part_done:
        JP next_part

; Validate HL .. HL+DE (inclusive). Preserve HL and BC; clobber DE; fail closed.
check_span:
        PUSH HL
        PUSH DE
        LD DE,6BC1h
        OR A
        SBC HL,DE
        POP DE
        POP HL
        JP C,bad_score
        PUSH HL
        ADD HL,DE
        JP C,bad_score
        EX DE,HL
        LD HL,(5CC5h)          ; native score/text upper memory limit
        OR A
        SBC HL,DE
        EX DE,HL
        POP HL
        JP C,bad_score
        ; Callers reinitialize DE before using it.
        RET

; Program changes: only configured voices, zero-based GM program numbers.
programs:
        LD HL,gm_programs
        LD A,(voice_count)
        LD C,A
        LD B,5
program_loop:
        LD A,0C5h
        SUB B
        CALL tx
        LD A,(HL)
        CALL tx
        INC HL
        DEC B
        DEC C
        JR NZ,program_loop
        RET

; Original DAC loop ~247/318/389 T-states per sample (3/4/5 voices).
; Approximate duration * N * tempo * sample time at 2.02752 MHz.
; Serial and housekeeping overhead add time. No LDOS clock dependency.
wait_duration:
        LD A,(duration)
        LD D,A
wait_outer:
        LD A,(unit)
        LD E,A
wait_unit:
        CALL check_break
        LD A,(heartbeat)
        DEC A
        JR NZ,heartbeat_store
        LD A,0FEh              ; Pico keepalive, not forwarded
        CALL tx
        LD A,16
heartbeat_store:
        LD (heartbeat),A
        LD A,(tempo)
        LD B,A
wait_tempo:
wait_count:
        LD C,23
wait_inner:
        DEC C
        JR NZ,wait_inner
        DJNZ wait_tempo
        DEC E
        JR NZ,wait_unit
        DEC D
        JR NZ,wait_outer
        RET

check_break:
        LD A,(3840h)          ; BREAK key (original compiler uses this)
        AND 04h
        JP NZ,stopped
        LD A,(3810h)          ; original numeric 0 = stop
        AND 01h
        JP NZ,stopped
        RET

; Shared sender, preserving both counters and both cursors.
note_on:
        PUSH BC
        LD C,80
        JR note_send
note_off:
        PUSH BC
        LD C,0
note_send:
        PUSH AF                ; pitch
        LD A,95h
        SUB B                  ; B = 5..1 -> status 90h..94h
        CALL tx
        POP AF
        CALL tx
        LD A,C
        CALL tx
        POP BC
        RET

; Send raw binary. Bounded wait for transmitter ready; preserve BC, HL, DE.
tx:
        PUSH BC
        LD C,A
        LD B,0
poll_tx:
        IN A,(0EAh)
        BIT 6,A
        JR NZ,tx_ready
        DJNZ poll_tx
        POP BC
        JP uart_fail
 tx_ready:
        LD A,C
        OUT (0EBh),A
        POP BC
        RET

; Only active notes need explicit note-offs; Pico adds controller cleanup.
cleanup:
        LD HL,active_notes
        LD B,5
cleanup_loop:
        LD A,(HL)
        OR A
        CALL NZ,note_off
        INC HL
        DJNZ cleanup_loop
        LD A,0F4h              ; close shared live session
        CALL tx
        RET
finished:
        CALL cleanup
        JP 6534h              ; original normal return (restores stack)
stopped:
        CALL cleanup
        JP 6AB6h              ; original abort/command path
bad_score:
        CALL cleanup
invalid_score:
        LD A,34h              ; native error 4 (invalid part/score)
        JP 6AA2h
uart_fail:
        ; Cannot guarantee note-off if UART fails. Do not recurse into tx.
        JP 6AB6h

part_ptr:  DW 0
voice_count: DB 0
unit:      DB 0
tempo:     DB 0
duration:  DB 0
heartbeat: DB 16
; GM1 zero-based: piano, strings, flute, clarinet, acoustic bass.
gm_programs: DB 0,48,73,71,32
active_notes: DB 0,0,0,0,0

; ORCHMIDI 0.1 - replacement playback backend, TRS-80 Model III
; Copyright 2026 project contributors. Original Orchestra-90 by Jon Bokelman.
; Build using build.py with the exact original orch90.cmd (not distributed).
; Uses RAM 5400h-58FEh, formerly five waveform pages. 58FFh is config.
; Native compiler finalization patched to skip waveform generation.
; Native PLAY entry at 6B10h patched to JP midi_play; editor remains intact.
; PICOOTG v0.4 live mode, 19200 8N1, channel 1, front-panel voice selection.
; IRQ state deliberately unchanged (native playback runs DI).
; All addresses/format inferred from supplied CMD; physical test required.

        ORG 5400h
midi_play:
        CALL 6A46h             ; native part selector (A = requested part)
        JP NZ,6A9Dh            ; original missing-part error
        LD HL,(6B16h)          ; selected part header, set by selector
        LD (part_ptr),HL
        XOR A
        LD HL,old_notes
        LD B,10
clear_lists:
        LD (HL),A
        INC HL
        DJNZ clear_lists
        OUT (0E8h),A           ; stock Model III UART initialization
        LD A,0FFh              ; 19200 baud both ways
        OUT (0E9h),A
        LD A,06Fh              ; 8N1, shared Pico interface
        OUT (0EAh),A
        LD A,58h               ; open shared live MIDI session
        CALL tx
        LD A,(67B1h)           ; compiler's runtime record stride: 4,5,6
        CP 4
        JP C,bad_score
        CP 7
        JP NC,bad_score
        LD (stride),A
        SUB 4
        ADD A,A
        ADD A,A
        ADD A,15              ; 15/19/23 inner iterations = 255/319/383 T
        LD (wait_count+1),A    ; self-modifying immediate, private RAM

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
        LD (next_ptr),DE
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
        LD (event_ptr),DE

next_event:
        CALL check_break
        LD HL,(event_ptr)
        LD DE,0
        CALL check_span
        LD A,(HL)              ; duration FF = end of this note list
        CP 0FFh
        JR Z,part_done
        OR A
        JP Z,bad_score
        LD (duration),A
        LD A,(stride)
        DEC A
        LD E,A
        LD D,0
        CALL check_span        ; validate record, including pitch bytes
        LD DE,new_notes
        LD B,5
        XOR A
clear_new:
        LD (DE),A
        INC DE
        DJNZ clear_new
        LD DE,new_notes
        LD A,(stride)
        DEC A
        LD B,A
        INC HL
read_pitch:
        LD A,(HL)
        INC HL
        SUB 38h                ; zero = rest, below 38h = percussion
        JR C,skip_pitch
        JR Z,skip_pitch
        CP 144                 ; valid pitch index 1..71
        JR NC,skip_pitch
        SRL A
        JR C,skip_pitch        ; table indices must be even byte offsets
        ADD A,11               ; index 49 = MIDI 60; inferred from DAC frequencies
        CP 21                  ; EMT-10 documented sounding range 21..108
        JR C,skip_pitch        ; omit out-of-range very low pitches
        PUSH HL
        PUSH BC
        LD HL,new_notes
        CALL contains          ; merge duplicate pitches on MIDI ch 1
        POP BC
        POP HL
        JR Z,skip_pitch
        LD (DE),A
        INC DE
skip_pitch:
        DJNZ read_pitch
        LD (event_ptr),HL
        CALL reconcile
        CALL wait_duration
        JP next_event
part_done:
        LD HL,(next_ptr)
        LD (part_ptr),HL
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
        ; DE need not be preserved: callers do not use it after validation.
        RET

; A = target note, HL = list of five slots. Returns Z iff present.
; Does not alter A or DE. Clobbers B/HL.
contains:
        LD B,5
contains_loop:
        CP (HL)
        RET Z
        INC HL
        DJNZ contains_loop
        RET

; First send removed pitches, then newly added pitches. Unchanged notes
; remain held (legato). Articulations compiled as rests are respected.
reconcile:
        LD HL,old_notes
        LD B,5
off_loop:
        LD A,(HL)
        INC HL
        OR A
        JR Z,off_next
        PUSH HL
        PUSH BC
        LD HL,new_notes
        CALL contains
        CALL NZ,note_off
        POP BC
        POP HL
off_next:
        DJNZ off_loop
        LD HL,new_notes
        LD B,5
on_loop:
        LD A,(HL)
        INC HL
        OR A
        JR Z,on_next
        PUSH HL
        PUSH BC
        LD HL,old_notes
        CALL contains
        CALL NZ,note_on
        POP BC
        POP HL
on_next:
        DJNZ on_loop
        LD HL,new_notes
        LD DE,old_notes
        LD BC,5
        LDIR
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

note_on:
        PUSH BC
        LD C,A
        LD A,90h
        CALL tx
        LD A,C
        CALL tx
        LD A,80               ; fixed velocity; EMT-10 front-panel timbre
        CALL tx
        POP BC
        RET
note_off:
        PUSH BC
        LD C,A
        LD A,90h
        CALL tx
        LD A,C
        CALL tx
        XOR A                 ; note-on velocity 0 = MIDI note off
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

; Explicit note offs for every tracked pitch, plus sustain release.
; Clear both old and new lists on abort (covers any incomplete transition).
cleanup:
        LD HL,old_notes
        LD B,10
cleanup_loop:
        LD A,(HL)
        OR A
        CALL NZ,note_off
        INC HL
        DJNZ cleanup_loop
        LD A,0B0h
        CALL tx
        LD A,64
        CALL tx
        XOR A
        CALL tx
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
        LD A,34h              ; native error 4 (invalid part/score)
        JP 6AA2h
uart_fail:
        ; Cannot guarantee note-off if UART fails. Do not recurse into tx.
        JP 6AB6h

part_ptr:  DW 0
next_ptr:  DW 0
event_ptr: DW 0
stride:    DB 0
unit:      DB 0
tempo:     DB 0
duration:  DB 0
old_notes: DB 0,0,0,0,0
new_notes: DB 0,0,0,0,0

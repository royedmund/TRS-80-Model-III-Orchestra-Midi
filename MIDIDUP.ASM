; MIDIDUP v0.2: generic simultaneous USB MIDI I/O
; 19200 8N1. Poll only; no unsolicited bytes. BREAK closes session.
        ORG 6000h
start:
        LD (savedsp),SP
        XOR A
        LD (tone),A
        OUT (0E8h),A
        LD A,0FFh
        OUT (0E9h),A
        LD A,6Fh
        OUT (0EAh),A
        LD HL,banner
        CALL print
        LD A,1
        LD (stage),A
        LD A,64h
        CALL send
        CALL recv
        LD (detail),A
        CP 64h
        JP NZ,bad_reply
        LD A,2
        LD (stage),A
choose:
        CALL 002Bh
        CP 1
        JP Z,exit
        AND 0DFh
        CP 81
        JP Z,exit
        CP 77
        JP Z,monitor_mode
        CP 84
        JP Z,thru_mode
        CP 71
        JP Z,gm_mode
        CP 66
        JP NZ,choose
        LD A,1
        LD (tone),A
monitor_mode:
        LD A,65h
        JP open
thru_mode:
        LD A,66h
        JP open
gm_mode:
        LD A,6Ah
open:
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD HL,open_msg
        CALL print
        LD A,(tone)
        OR A
        JP Z,poll
        LD HL,note_on
        CALL transmit
        LD DE,10000
tone_delay:
        DEC DE
        LD A,D
        OR E
        JP NZ,tone_delay
        LD HL,note_off
        CALL transmit
poll:
        LD A,(3840h)
        AND 4
        JP NZ,close
        LD A,3
        LD (stage),A
        LD A,67h
        CALL send
        LD HL,frame
        LD B,9
read_frame:
        CALL recv
        LD (HL),A
        INC HL
        DJNZ read_frame
        LD A,(frame)
        LD (detail),A
        OR A
        JP Z,poll
        CP 1
        JP Z,event
        CP 2
        JP NZ,bad_reply
        LD HL,overflow_msg
        CALL print
        JP poll
event:
        ; Display timestamp MSB first, then CIN and MIDI bytes.
        LD HL,frame+4
        LD B,4
time_loop:
        LD A,(HL)
        CALL hex
        DEC HL
        DJNZ time_loop
        LD A,32
        CALL put
        LD HL,frame+5
        LD B,4
data_loop:
        LD A,(HL)
        CALL hex
        LD A,32
        CALL put
        INC HL
        DJNZ data_loop
        LD A,13
        CALL put
        JP poll
close:
        LD A,4
        LD (stage),A
        LD A,69h
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD HL,done_msg
        CALL print
        JP exit
transmit:
        PUSH HL
        LD A,68h
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        POP HL
        LD B,6
tx_body:
        LD A,(HL)
        CALL send
        INC HL
        DJNZ tx_body
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        RET
hex:
        PUSH AF
        SRL A
        SRL A
        SRL A
        SRL A
        CALL nibble
        POP AF
        AND 15
nibble:
        CP 10
        JR C,digit
        ADD A,7
digit:
        ADD A,48
        JP put
put:
        PUSH AF
        PUSH BC
        PUSH DE
        PUSH HL
        CALL 0033h
        POP HL
        POP DE
        POP BC
        POP AF
        RET
print:
        LD A,(HL)
        OR A
        RET Z
        CALL put
        INC HL
        JR print
send:
        PUSH BC
        PUSH DE
        LD C,A
        LD DE,0
tx_wait:
        IN A,(0EAh)
        BIT 6,A
        JP NZ,tx_ready
        DEC DE
        LD A,D
        OR E
        JP NZ,tx_wait
        LD A,1
        JP reason_error
tx_ready:
        LD A,C
        OUT (0EBh),A
        POP DE
        POP BC
        RET
recv:
        PUSH BC
        PUSH DE
        LD DE,0
rx_wait:
        IN A,(0EAh)
        BIT 7,A
        JP NZ,rx_ready
        DEC DE
        LD A,D
        OR E
        JP NZ,rx_wait
        LD A,2
        JP reason_error
rx_ready:
        LD (detail),A
        AND 38h
        JP Z,rx_ok
        LD A,3
        JP reason_error
rx_ok:
        IN A,(0EBh)
        POP DE
        POP BC
        RET
bad_reply:
        LD A,4
reason_error:
        LD (reason),A
        LD SP,(savedsp)
        LD HL,error_msg
        CALL print
        LD A,(stage)
        CALL hex
        LD HL,reason_msg
        CALL print
        LD A,(reason)
        CALL hex
        LD HL,detail_msg
        CALL print
        LD A,(detail)
        CALL hex
        LD A,13
        CALL put
exit:
        LD SP,(savedsp)
        JP 402Dh
savedsp: DW 0
tone: DB 0
stage: DB 0
reason: DB 0
detail: DB 0
frame: DB 0,0,0,0,0,0,0,0,0
banner: DB 13,77,73,68,73,68,85,80,32,86,48,46,50,32,45,32,71,69,78,69,82,73,67,32,77,73,68,73,32,73,47,79,13,77,61,77,79,78,73,84,79,82,32,32,84,61,84,82,65,78,83,80,65,82,69,78,84,32,84,72,82,85,32,32,71,61,71,77,49,32,84,72,82,85,13,66,61,84,69,83,84,32,84,79,78,69,32,32,81,61,81,85,73,84,32,32,66,82,69,65,75,61,67,76,79,83,69,13,0
overflow_msg: DB 13,73,78,80,85,84,32,79,86,69,82,70,76,79,87,32,45,32,69,86,69,78,84,83,32,76,79,83,84,13,0
done_msg: DB 13,77,79,78,73,84,79,82,32,67,76,79,83,69,68,13,0
error_msg: DB 13,76,73,78,75,32,69,82,82,79,82,32,83,84,65,71,69,61,0
reason_msg: DB 32,82,69,65,83,79,78,61,0
detail_msg: DB 32,68,69,84,65,73,76,61,0
open_msg: DB 13,68,85,80,76,69,88,32,79,80,69,78,32,79,75,13,84,73,77,69,32,40,85,83,41,32,32,67,73,78,32,83,84,65,84,85,83,32,68,49,32,68,50,13,0

note_on: DB 9,144,60,80,21,131
note_off: DB 8,128,60,0,122,161

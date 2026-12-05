; MIDICFG v0.1: USB identification and MiniLab/EMT10 diagnostic
; 19200 8N1. Poll only; no unsolicited bytes. BREAK closes session.
        ORG 6000h
start:
        LD (savedsp),SP
        XOR A
        OUT (0E8h),A
        LD A,0FFh
        OUT (0E9h),A
        LD A,6Fh
        OUT (0EAh),A
        LD HL,banner
        CALL print
        LD A,1
        LD (stage),A
        LD A,5Dh
        CALL send
        LD HL,frame
        LD B,9
info_loop:
        CALL recv
        LD (HL),A
        INC HL
        DJNZ info_loop
        LD A,(frame)
        LD (detail),A
        CP 5Dh
        JP NZ,bad_reply
        LD A,(frame+1)
        LD (detail),A
        CP 1
        JP NZ,bad_reply
        LD HL,id_msg
        CALL print
        LD A,(frame+4)
        CALL hex
        LD A,(frame+3)
        CALL hex
        LD A,58
        CALL put
        LD A,(frame+6)
        CALL hex
        LD A,(frame+5)
        CALL hex
        LD HL,flags_msg
        CALL print
        LD A,(frame+2)
        CALL hex
        LD A,13
        CALL put
        CALL auto_profile
        LD HL,chosen_msg
        CALL print
        LD HL,(profile_name)
        CALL print
        LD HL,menu_msg
        CALL print
choose:
        CALL 002Bh
        CP 1
        JP Z,exit
        CP 13
        JP Z,selected
        CP 49
        JP Z,pick0
        CP 50
        JP Z,pick1
        AND 0DFh
        CP 81
        JP Z,exit
        CP 84
        JP Z,tone_test
        JP choose
pick0:
        CALL select0
        JP selected
pick1:
        CALL select1
selected:
        LD HL,chosen_msg
        CALL print
        LD HL,(profile_name)
        CALL print
        LD A,13
        CALL put
        LD A,2
        LD (stage),A
        LD A,5Ah
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD HL,open_msg
        CALL print
poll:
        LD A,(3840h)
        AND 4
        JP NZ,close
        LD A,3
        LD (stage),A
        LD A,5Bh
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
        CALL label_event
        LD A,13
        CALL put
        JP poll
label_event:
        LD A,(frame+6)
        AND 0F0h
        CP 0B0h
        JP Z,cc_label
        CP 0C0h
        RET NZ
        LD HL,(pc_ptr)
        JP lookup
cc_label:
        LD HL,(cc_ptr)
lookup:
        LD A,(frame+7)
        LD C,A
lookup_loop:
        LD A,(HL)
        CP 255
        RET Z
        CP C
        JP Z,found
        INC HL
        INC HL
        INC HL
        JP lookup_loop
found:
        INC HL
        LD E,(HL)
        INC HL
        LD D,(HL)
        EX DE,HL
        JP print
tone_test:
        LD A,5
        LD (stage),A
        LD A,(frame+2)
        LD (detail),A
        AND 3
        CP 3
        JP NZ,bad_reply
        LD HL,tone_msg
        CALL print
        LD A,58h
        CALL send
        LD HL,tone_data
        LD B,2
        CALL send_stream
        LD HL,note_on
        LD B,3
        CALL send_stream
        LD DE,30000
tone_delay:
        DEC DE
        LD A,D
        OR E
        JP NZ,tone_delay
        LD HL,note_off
        LD B,3
        CALL send_stream
        LD A,0F4h
        CALL send
        JP exit
send_stream:
        LD A,(HL)
        CALL send
        INC HL
        DJNZ send_stream
        RET
close:
        LD A,4
        LD (stage),A
        LD A,5Ch
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD HL,done_msg
        CALL print
        JP exit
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
cc_ptr: DW 0
pc_ptr: DW 0
profile_name: DW 0
stage: DB 0
reason: DB 0
detail: DB 0
frame: DB 0,0,0,0,0,0,0,0,0
banner: DB 13,77,73,68,73,67,70,71,32,86,48,46,49,32,45,32,85,83,66,32,73,68,32,47,32,80,82,79,70,73,76,69,32,84,69,83,84,13,0
overflow_msg: DB 13,73,78,80,85,84,32,79,86,69,82,70,76,79,87,32,45,32,69,86,69,78,84,83,32,76,79,83,84,13,0
done_msg: DB 13,77,79,78,73,84,79,82,32,67,76,79,83,69,68,13,0
error_msg: DB 13,76,73,78,75,32,69,82,82,79,82,32,83,84,65,71,69,61,0
reason_msg: DB 32,82,69,65,83,79,78,61,0
detail_msg: DB 32,68,69,84,65,73,76,61,0
open_msg: DB 13,77,73,68,73,32,73,78,80,85,84,32,79,80,69,78,32,79,75,13,0
id_msg: DB 85,83,66,32,86,73,68,58,80,73,68,32,0
flags_msg: DB 32,70,76,65,71,83,32,0
chosen_msg: DB 13,80,82,79,70,73,76,69,58,32,0
menu_msg: DB 13,69,78,84,69,82,61,65,85,84,79,32,32,49,61,71,69,78,69,82,73,67,32,32,50,61,69,77,84,49,48,32,32,84,61,84,79,78,69,32,32,81,61,69,88,73,84,13,0
tone_msg: DB 13,69,77,84,49,48,32,80,73,65,78,79,32,84,69,83,84,32,45,32,87,65,73,84,32,70,79,82,32,82,69,65,68,89,32,76,69,68,13,0
tone_data: DB 192,0
note_on: DB 144,60,80
note_off: DB 144,60,0
; @PROFILE_DATA@

; MIDIRX v0.1: native RP2350 alpha.3 MIDI input monitor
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
        LD A,5Ah
        CALL send
        CALL recv
        CP 6
        JP NZ,link_error
poll:
        LD A,(3840h)
        AND 4
        JP NZ,close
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
        OR A
        JP Z,poll
        CP 1
        JP Z,event
        CP 2
        JP NZ,link_error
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
        LD A,5Ch
        CALL send
        CALL recv
        CP 6
        JP NZ,link_error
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
        JP link_error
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
        JP link_error
rx_ready:
        AND 38h
        JP NZ,link_error
        IN A,(0EBh)
        POP DE
        POP BC
        RET
link_error:
        LD SP,(savedsp)
        LD HL,error_msg
        CALL print
exit:
        LD SP,(savedsp)
        JP 402Dh
savedsp: DW 0
frame: DB 0,0,0,0,0,0,0,0,0
banner: DB 13,77,73,68,73,82,88,32,86,48,46,49,32,45,32,66,82,69,65,75,32,84,79,32,69,88,73,84,13,84,73,77,69,32,40,85,83,41,32,32,67,73,78,32,83,84,65,84,85,83,32,68,49,32,68,50,13,0
overflow_msg: DB 13,73,78,80,85,84,32,79,86,69,82,70,76,79,87,32,45,32,69,86,69,78,84,83,32,76,79,83,84,13,0
done_msg: DB 13,77,79,78,73,84,79,82,32,67,76,79,83,69,68,13,0
error_msg: DB 13,76,73,78,75,32,69,82,82,79,82,32,45,32,87,65,73,84,32,49,48,83,32,79,82,32,82,69,83,69,84,32,80,73,67,79,13,0

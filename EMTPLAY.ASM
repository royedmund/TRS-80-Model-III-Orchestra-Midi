; EMTPLAY v0.1: opt-in Pico EMT-10 session; BREAK closes.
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
choose:
        CALL 002Bh
        CP 1
        JP Z,exit
        AND 0DFh
        CP 81
        JP Z,exit
        CP 67
        JP Z,local_mode
        CP 83
        JP Z,thru_mode
        JP choose
local_mode:
        LD A,60h
        JP open
thru_mode:
        LD A,61h
open:
        LD (detail),A
        PUSH AF
        LD A,1
        LD (stage),A
        POP AF
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD HL,active_msg
        CALL print
loop:
        LD A,(3840h)
        AND 4
        JP NZ,close
        LD A,2
        LD (stage),A
        LD A,63h
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD DE,5000
delay:
        LD A,(3840h)
        AND 4
        JP NZ,close
        DEC DE
        LD A,D
        OR E
        JP NZ,delay
        JP loop
close:
        LD A,3
        LD (stage),A
        LD A,62h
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
stage: DB 0
reason: DB 0
detail: DB 0
banner: DB 13,69,77,84,80,76,65,89,32,86,48,46,49,32,45,32,89,65,77,65,72,65,32,69,77,84,45,49,48,13,67,61,76,79,67,65,76,32,68,73,78,32,47,32,67,79,78,84,82,79,76,83,32,79,78,76,89,13,83,61,85,83,66,32,83,79,70,84,32,84,72,82,85,32,40,76,79,67,65,76,32,68,73,78,32,79,70,70,41,13,81,61,81,85,73,84,13,0
active_msg: DB 13,69,77,84,49,48,32,80,82,79,70,73,76,69,32,65,67,84,73,86,69,32,45,32,66,82,69,65,75,32,84,79,32,69,88,73,84,13,0
done_msg: DB 13,69,77,84,49,48,32,80,82,79,70,73,76,69,32,67,76,79,83,69,68,13,0
error_msg: DB 13,76,73,78,75,32,69,82,82,79,82,32,83,84,65,71,69,61,0
reason_msg: DB 32,82,69,65,83,79,78,61,0
detail_msg: DB 32,68,69,84,65,73,76,61,0

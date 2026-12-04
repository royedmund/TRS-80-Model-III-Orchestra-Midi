; MIDIWORK v0.1 — independent Model III workstation transport test
; 19200 8N1. Native Orchestra editor remains ORCHMIDI/CMD.
        ORG 6000h
start:
        LD (savedsp),SP
        XOR A
        OUT (0E8h),A
        LD A,0FFh
        OUT (0E9h),A
        LD A,6Fh
        OUT (0EAh),A
menu:
        LD HL,menu_msg
        CALL print
menu_key:
        CALL 002Bh
        CP 1
        JP Z,exit
        AND 0DFh
        CP 81
        JP Z,exit
        CP 67
        JP Z,clock_demo
        CP 75
        JP Z,keys
        JP menu_key
clock_demo:
        LD A,59h
        CALL send
        CALL recv
        CP 59h
        JP NZ,link_error
        LD A,0A5h
        CALL send
        CALL ack
        LD HL,header
        LD B,6
        CALL stream
        CALL ack
        LD HL,block
        LD B,70
        CALL stream
        CALL ack
        LD A,51h
        CALL send
        CALL recv
        CP 10h
        JP NZ,link_error
        LD HL,clock_msg
        CALL print
poll:
        LD A,(3840h)
        AND 4
        JP NZ,cancel
        CALL 002Bh
        CP 1
        JP Z,cancel
        LD A,3Fh
        CALL send
        CALL recv
        CP 10h
        JP NZ,done
        LD DE,3000
poll_pause:
        DEC DE
        LD A,D
        OR E
        JP NZ,poll_pause
        JP poll
done:
        CP 11h
        JP NZ,link_error
        LD HL,done_msg
        CALL print
        JP exit
cancel:
        LD A,18h
        CALL send
        CALL recv
        JP exit
keys:
        LD HL,key_msg
        CALL print
        LD A,58h
        CALL send
        LD A,0C0h
        CALL send
        XOR A
        CALL send
        XOR A
        LD (idle),A
key_loop:
        LD A,(3840h)
        AND 4
        JP NZ,close_live
        CALL 002Bh
        CP 1
        JP Z,close_live
        AND 0DFh
        CP 81
        JP Z,close_live
        LD HL,key_table
        LD B,8
find_key:
        CP (HL)
        JP Z,hit
        INC HL
        INC HL
        DJNZ find_key
        LD A,(idle)
        INC A
        LD (idle),A
        JP NZ,key_loop
        LD A,0FEh
        CALL send
        JP key_loop
hit:
        INC HL
        LD A,(HL)
        LD (note),A
        LD A,90h
        CALL send
        LD A,(note)
        CALL send
        LD A,80
        CALL send
        LD DE,6000
key_delay:
        DEC DE
        LD A,D
        OR E
        JP NZ,key_delay
        LD A,90h
        CALL send
        LD A,(note)
        CALL send
        XOR A
        CALL send
key_release:
        LD A,(3840h)
        AND 4
        JP NZ,close_live
        CALL 002Bh
        CP 1
        JP Z,close_live
        OR A
        JP Z,key_loop
        LD A,(idle)
        INC A
        LD (idle),A
        JP NZ,key_release
        LD A,0FEh
        CALL send
        JP key_release
close_live:
        LD A,0F4h
        CALL send
        JP exit
stream:
        LD A,(HL)
        CALL send
        INC HL
        DJNZ stream
        RET
ack:
        CALL recv
        CP 6
        RET Z
        JP link_error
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
print:
        LD A,(HL)
        OR A
        RET Z
        PUSH HL
        CALL 0033h
        POP HL
        INC HL
        JP print
link_error:
        LD SP,(savedsp)
        LD HL,error_msg
        CALL print
exit:
        LD SP,(savedsp)
        JP 402Dh
savedsp: DW 0
idle: DB 0
note: DB 0
key_table: DB 65,60,83,62,68,64,70,65,71,67,72,69,74,71,75,72
header: DB 67,0,0,0,113,128
block: DB 66,77,84,104,100,0,0,0,6,0,0,0,1,0,96,77,84,114,107,0,0,0,45,0,255,81,3,7,161,32,0,192,0,0,144,60,90,96,128,60,0,0,144,64,90,96,128,64,0,0,255,81,3,6,26,128,0,144,67,90,96,128,67,0,96,255,47,0,47,65
menu_msg: DB 13,77,73,68,73,87,79,82,75,32,86,48,46,49,32,45,32,90,56,48,32,77,73,68,73,32,87,79,82,75,83,84,65,84,73,79,78,13,67,32,67,76,79,67,75,32,84,69,83,84,32,32,75,32,75,69,89,66,79,65,82,68,32,32,81,32,69,88,73,84,13,0
clock_msg: DB 13,67,76,79,67,75,32,84,69,83,84,58,32,49,50,48,32,84,72,69,78,32,49,53,48,32,66,80,77,46,32,66,82,69,65,75,32,67,65,78,67,69,76,83,46,13,0
key_msg: DB 13,65,32,83,32,68,32,70,32,71,32,72,32,74,32,75,32,61,32,67,32,77,65,74,79,82,46,32,81,32,79,82,32,66,82,69,65,75,32,69,88,73,84,46,13,0
done_msg: DB 13,67,76,79,67,75,32,84,69,83,84,32,67,79,77,80,76,69,84,69,46,32,87,65,73,84,32,70,79,82,32,82,69,65,68,89,32,76,69,68,46,13,0
error_msg: DB 13,76,73,78,75,32,69,82,82,79,82,46,32,87,65,73,84,32,70,79,82,32,82,69,65,68,89,32,76,69,68,32,79,82,32,82,69,83,69,84,32,80,73,67,79,46,13,0

; MIDIOLED v0.1: explicit USB logical cable bench test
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
        LD A,5Eh
        CALL send
        LD HL,info
        LD B,8
read_info:
        CALL recv
        LD (HL),A
        INC HL
        DJNZ read_info
        LD A,(info)
        LD (detail),A
        CP 5Eh
        JP NZ,bad_reply
        LD A,(info+1)
        LD (detail),A
        CP 1
        JP NZ,bad_reply
        LD A,(info+2)
        LD (detail),A
        CP 1
        JP NZ,bad_reply
        LD HL,route_msg
        CALL print
        LD HL,info+3
        LD B,5
show_info:
        LD A,(HL)
        CALL hex
        LD A,32
        CALL put
        INC HL
        DJNZ show_info
        LD HL,menu
        CALL print
choose:
        CALL 002Bh
        CP 1
        JP Z,exit
        AND 0DFh
        CP 81
        JP Z,exit
        CP 84
        JP Z,text_mode
        CP 70
        JP Z,fader_mode
        CP 78
        JP Z,knob_mode
        CP 80
        JP Z,voice_mode
        CP 73
        JP Z,init_mode
        CP 68
        JP Z,din_mode
        CP 75
        JP Z,input_mode
        CP 88
        JP Z,disconnect_mode
        JP choose
text_mode:
        LD HL,table0
        JP cable
knob_mode:
        LD HL,table1
        JP cable
fader_mode:
        LD HL,table2
        JP cable
voice_mode:
        LD HL,table3
        JP cable
init_mode:
        LD HL,table4
        JP cable
din_mode:
        LD HL,table5
        JP cable
input_mode:
        LD HL,table6
        JP cable
disconnect_mode:
        LD HL,table7
cable:
        LD (table_ptr),HL
        LD HL,cable_msg
        CALL print
choose_cable:
        CALL 002Bh
        CP 1
        JP Z,exit
        CP 48
        JP C,choose_cable
        CP 58
        JP C,digit_cable
        AND 0DFh
        CP 65
        JP C,choose_cable
        CP 71
        JP NC,choose_cable
        SUB 55
        JP cable_ok
digit_cable:
        SUB 48
cable_ok:
        LD B,A
        LD HL,(table_ptr)
        LD DE,37
        OR A
        JP Z,offset_ready
add_offset:
        ADD HL,DE
        DJNZ add_offset
offset_ready:
        LD (table_ptr),HL
        LD A,2
        LD (stage),A
        LD A,5Fh
        CALL send
        CALL recv
        LD (detail),A
        CP 6
        JP NZ,bad_reply
        LD A,3
        LD (stage),A
        LD HL,(table_ptr)
        LD B,37
send_body:
        LD A,(HL)
        CALL send
        INC HL
        DJNZ send_body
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
table_ptr: DW 0
stage: DB 0
reason: DB 0
detail: DB 0
info: DB 0,0,0,0,0,0,0,0
banner: DB 13,77,73,68,73,79,76,69,68,32,86,48,46,49,32,45,32,77,73,78,73,76,65,66,32,51,32,85,83,66,32,66,69,78,67,72,13,0
route_msg: DB 73,78,47,79,85,84,32,67,79,85,78,84,83,44,32,83,79,85,78,68,44,32,79,76,69,68,44,32,73,78,80,85,84,32,40,72,69,88,41,13,0
menu: DB 13,84,61,84,69,88,84,32,78,61,75,78,79,66,32,70,61,70,65,68,69,82,32,80,61,86,79,73,67,69,32,73,61,73,78,73,84,13,68,61,68,73,78,32,82,79,85,84,69,32,75,61,73,78,80,85,84,32,82,79,85,84,69,32,88,61,82,69,76,69,65,83,69,32,81,61,81,85,73,84,13,0
cable_msg: DB 13,85,83,66,32,67,65,66,76,69,32,48,45,70,32,40,86,69,82,73,70,89,32,68,69,83,67,82,73,80,84,79,82,41,58,32,0
done_msg: DB 13,65,67,75,32,45,32,67,72,69,67,75,32,79,76,69,68,32,79,82,32,82,79,85,84,69,13,0
error_msg: DB 13,76,73,78,75,32,69,82,82,79,82,32,83,84,65,71,69,61,0
reason_msg: DB 32,82,69,65,83,79,78,61,0
detail_msg: DB 32,68,69,84,65,73,76,61,0
; @OLED_TABLES@
